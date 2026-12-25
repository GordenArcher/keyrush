#pragma once

#include <array>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "game/words/TextOptions.hpp"
#include "game/words/Words.hpp"

// Wraps the RNG so the game can take an explicit seed instead of reaching
// for random_device inline, which keeps --seed reproducible.
class WordPicker {
    // Chosen so punctuation shows up often enough to feel different without
    // turning every line into a symbol exercise. Percentages keep the RNG
    // rolls readable compared with fractional distributions.
    static constexpr int NUMBER_CHANCE_PERCENT = 15;
    static constexpr int PUNCTUATION_CHANCE_PERCENT = 25;
    // Kept as an array so adding a mark later only touches this list. Curly
    // quotes and typographic dashes are intentionally out: hard to type on a
    // plain keyboard and harder to tell apart from ASCII on some terminals.
    static constexpr std::array<std::string_view, 6> PUNCTUATION_SUFFIXES = {
        ",", ".", "!", "?", ";", ":"};

public:
    // Explicit seed rather than device randomness inside the constructor so
    // --seed and retries can reproduce the same word stream from one value.
    // Options default to plain words. Custom words replace the bank when
    // --words is passed; an empty vector falls back to the compiled list.
    explicit WordPicker(uint32_t seed, TextOptions options = {},
                        std::vector<std::string> customWords = {})
        : words_(customWords.empty() ? defaultWords() : std::move(customWords)),
          rng_(seed),
          pick_(0, words_.size() - 1),
          chance_(0, 99),
          number_(1, 999),
          punctuationKind_(0, PUNCTUATION_SUFFIXES.size() - 1),
          options_(options) {}

    // The distribution is kept as a member so the bounds are only built once;
    // the word bank is fixed after construction and never resized.
    std::string nextWord() {
        return words_[pick_(rng_)];
    }

    // Generates one typed chunk for harder modes. Plain mode delegates
    // straight to nextWord without rolling extra values so enabling or
    // disabling these options does not disturb the seeded word sequence.
    std::string nextToken() {
        // Roll number substitution before picking a word so numbers replace a
        // whole token instead of sitting next to trailing punctuation.
        if (options_.numbers &&
            chance_(rng_) < NUMBER_CHANCE_PERCENT) {
            // The number occupies the sentence-start slot; clearing the flag
            // keeps the next word lowercase instead of capitalising mid-sentence.
            capitalizeNext_ = false;
            return std::to_string(number_(rng_));
        }

        std::string word = nextWord();
        if (options_.punctuation) {
            // Capitalising after sentence enders matches how typed prose reads,
            // while the very first word starts capitalised for the same reason.
            if (capitalizeNext_) {
                word[0] = static_cast<char>(std::toupper(
                    static_cast<unsigned char>(word[0])));
                capitalizeNext_ = false;
            }
            // Roll punctuation after the word so the suffix attaches cleanly
            // and the next token sees the updated sentence state.
            if (chance_(rng_) < PUNCTUATION_CHANCE_PERCENT) {
                const std::string_view suffix =
                    PUNCTUATION_SUFFIXES[punctuationKind_(rng_)];
                word += suffix;
                // Only sentence-ending marks capitalise the next word; commas,
                // semicolons, and colons keep the sentence running.
                capitalizeNext_ = isSentenceEnd(suffix.back());
            }
        }
        return word;
    }

    // Words are joined with single spaces and wrapped at render time. Baking
    // newlines into the text made wrapping depend on an assumed terminal width.
    std::string makeText(int wordCount) {
        std::string text;
        for (int i = 0; i < wordCount; ++i) {
            // Separator goes before every word except the first so the count
            // maps directly to wordCount with no trailing space to trim.
            if (i > 0) text += ' ';
            text += nextToken();
        }
        return text;
    }

private:
    // Copied once per picker instead of holding a pointer to WORDS so custom
    // banks and the compiled bank share the same indexing code path.
    static std::vector<std::string> defaultWords() {
        return std::vector<std::string>(WORDS.begin(), WORDS.end());
    }

    std::vector<std::string> words_;
    std::mt19937 rng_;
    std::uniform_int_distribution<size_t> pick_;
    std::uniform_int_distribution<int> chance_;
    std::uniform_int_distribution<int> number_;
    std::uniform_int_distribution<size_t> punctuationKind_;
    TextOptions options_;
    // Starts true so punctuation mode opens with a capital letter like prose.
    bool capitalizeNext_ = true;

    static bool isSentenceEnd(char mark) {
        return mark == '.' || mark == '!' || mark == '?';
    }
};

// Mixes random_device with the clock because some platforms hand back the
// same device value on every process start. The clock term keeps runs distinct.
inline uint32_t randomSeed() {
    std::random_device device;
    // Mix both device words so a platform whose random_device only returns
    // 32 useful bits still contributes the full call result.
    const uint64_t deviceBits =
        (static_cast<uint64_t>(device()) << 32) ^ static_cast<uint64_t>(device());
    // Time term breaks ties when random_device is deterministic, which is
    // common on sandboxed or containerised systems.
    const uint64_t timeBits = static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    return static_cast<uint32_t>(deviceBits ^ timeBits);
}
