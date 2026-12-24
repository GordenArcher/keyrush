#pragma once

#include <chrono>
#include <cstdint>
#include <random>
#include <string>

#include "game/words/Words.hpp"

// Wraps the RNG so the game can take an explicit seed instead of reaching
// for random_device inline, which keeps --seed reproducible.
class WordPicker {
public:
    // Explicit seed rather than device randomness inside the constructor so
    // --seed and retries can reproduce the same word stream from one value.
    explicit WordPicker(uint32_t seed)
        : rng_(seed), pick_(0, WORDS.size() - 1) {}

    // The distribution is kept as a member so the bounds are only built once;
    // WORDS is fixed at compile time and never resized.
    std::string nextWord() {
        return std::string(WORDS[pick_(rng_)]);
    }

    // Words are joined with single spaces and wrapped at render time. Baking
    // newlines into the text made wrapping depend on an assumed terminal width.
    std::string makeText(int wordCount) {
        std::string text;
        for (int i = 0; i < wordCount; ++i) {
            // Separator goes before every word except the first so the count
            // maps directly to wordCount with no trailing space to trim.
            if (i > 0) text += ' ';
            text += nextWord();
        }
        return text;
    }

private:
    std::mt19937 rng_;
    std::uniform_int_distribution<size_t> pick_;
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
