#pragma once

#include <cctype>
#include <sstream>
#include <string>
#include <vector>

#include "game/words/WordPicker.hpp"
#include "harness/TestRunner.hpp"

namespace words_test {

inline std::vector<std::string> splitWords(const std::string& text) {
    std::istringstream stream(text);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) words.push_back(word);
    return words;
}

inline bool isWordInBank(const std::string& word) {
    for (const std::string_view candidate : WORDS) {
        if (candidate == word) return true;
    }
    return false;
}

inline bool isPunctuationChar(char c) {
    const std::string marks = ".,!?;:";
    return marks.find(c) != std::string::npos;
}

inline bool isAllDigits(const std::string& token) {
    if (token.empty()) return false;
    for (const char c : token) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

inline void registerTests(TestRunner& runner) {
    runner.add("word picker is deterministic for a seed", [] {
        WordPicker first(1234);
        WordPicker second(1234);
        for (int i = 0; i < 20; ++i) {
            CHECK_EQ(first.nextWord(), second.nextWord());
        }
    });

    runner.add("word picker differs across seeds", [] {
        WordPicker first(1);
        WordPicker second(2);
        bool anyDifference = false;
        for (int i = 0; i < 20; ++i) {
            if (first.nextWord() != second.nextWord()) anyDifference = true;
        }
        CHECK(anyDifference);
    });

    runner.add("word picker builds request text", [] {
        WordPicker picker(99);
        const std::string text = picker.makeText(25);
        const std::vector<std::string> words = splitWords(text);
        CHECK_EQ(words.size(), 25u);
        CHECK(text.find("  ") == std::string::npos);
        for (const std::string& word : words) {
            bool found = false;
            for (const std::string_view candidate : WORDS) {
                if (candidate == word) found = true;
            }
            CHECK(found);
        }
    });

    runner.add("word picker handles zero words", [] {
        WordPicker picker(5);
        CHECK_EQ(picker.makeText(0), "");
    });

    runner.add("word picker uses custom word bank", [] {
        WordPicker first(7, TextOptions{}, {"alpha", "beta", "gamma"});
        WordPicker second(7, TextOptions{}, {"alpha", "beta", "gamma"});
        bool sawAlpha = false;
        bool sawBeta = false;
        for (int i = 0; i < 30; ++i) {
            const std::string word = first.nextWord();
            const std::string mirror = second.nextWord();
            CHECK(word == "alpha" || word == "beta" || word == "gamma");
            if (word == "alpha") sawAlpha = true;
            if (word == "beta") sawBeta = true;
            CHECK_EQ(word, mirror);
        }
        // Determinism also holds for full generated text from a custom bank.
        first = WordPicker(7, TextOptions{}, {"alpha", "beta", "gamma"});
        second = WordPicker(7, TextOptions{}, {"alpha", "beta", "gamma"});
        CHECK_EQ(first.makeText(12), second.makeText(12));
        CHECK(sawAlpha || sawBeta);
    });

    runner.add("word picker punctuation mode adds marks and capitals", [] {
        WordPicker picker(42, TextOptions{true, false});
        const std::string text = picker.makeText(80);
        // First word is capitalised like prose; sentence enders keep doing
        // that later, while commas and colons do not.
        CHECK(std::isupper(static_cast<unsigned char>(text[0])));
        bool sawPunctuation = false;
        for (const char c : text) {
            if (std::isdigit(static_cast<unsigned char>(c))) {
                CHECK(false);
            }
            if (isPunctuationChar(c)) {
                sawPunctuation = true;
                continue;
            }
            CHECK(std::islower(static_cast<unsigned char>(c)) ||
                  std::isupper(static_cast<unsigned char>(c)) || c == ' ');
        }
        CHECK(sawPunctuation);
    });

    runner.add("word picker numbers mode mixes digits into text", [] {
        WordPicker picker(7, TextOptions{false, true});
        const std::string text = picker.makeText(120);
        const std::vector<std::string> tokens = splitWords(text);
        CHECK_EQ(tokens.size(), 120u);
        bool sawNumber = false;
        for (const std::string& token : tokens) {
            if (isAllDigits(token)) {
                sawNumber = true;
                const int value = std::stoi(token);
                CHECK(value >= 1 && value <= 999);
            } else {
                CHECK(isWordInBank(token));
            }
        }
        CHECK(sawNumber);
        CHECK(text.find_first_of(".,!?;:") == std::string::npos);
    });

    runner.add("word picker harder modes stay deterministic per seed", [] {
        TextOptions options{true, true};
        WordPicker first(99, options);
        WordPicker second(99, options);
        const std::string firstText = first.makeText(120);
        const std::string secondText = second.makeText(120);
        CHECK_EQ(firstText, secondText);
        bool sawDigit = false;
        bool sawPunctuation = false;
        for (const char c : firstText) {
            if (std::isdigit(static_cast<unsigned char>(c))) sawDigit = true;
            if (isPunctuationChar(c)) sawPunctuation = true;
        }
        CHECK(sawDigit);
        CHECK(sawPunctuation);
    });
}

}
