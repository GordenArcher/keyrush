#pragma once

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
}

}
