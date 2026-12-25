#pragma once

#include <string>
#include <vector>

#include "harness/TestRunner.hpp"
#include "input/utf8/Utf8.hpp"
#include "terminal/render/lane/WordLane.hpp"

namespace word_lane_test {

inline void registerTests(TestRunner& runner) {
    runner.add("word lane splits tokens with space offsets", [] {
        const std::vector<std::string> chars = utf8::splitChars("by cat, 42");
        const std::vector<WordToken> tokens = splitWordTokens(chars);
        CHECK_EQ(tokens.size(), 3u);
        CHECK_EQ(tokens[0].start, 0u);
        CHECK_EQ(tokens[0].end, 2u);
        CHECK_EQ(tokens[1].start, 3u);
        CHECK_EQ(tokens[1].end, 7u);
        CHECK_EQ(tokens[2].start, 8u);
        CHECK_EQ(tokens[2].end, 10u);
        CHECK_EQ(tokenText(chars, tokens[1]), "cat,");
    });

    runner.add("word lane handles empty and single-word text", [] {
        CHECK(splitWordTokens({}).empty());
        const std::vector<std::string> chars = utf8::splitChars("night");
        const std::vector<WordToken> tokens = splitWordTokens(chars);
        CHECK_EQ(tokens.size(), 1u);
        CHECK_EQ(tokens[0].start, 0u);
        CHECK_EQ(tokens[0].end, 5u);
    });

    runner.add("word lane keeps trailing space on finished word", [] {
        const std::vector<WordToken> tokens =
            splitWordTokens(utf8::splitChars("by cat"));
        CHECK_EQ(findActiveWordIndex(tokens, 0), 0u);
        CHECK_EQ(findActiveWordIndex(tokens, 1), 0u);
        // Cursor index 2 is the separator space after the first word.
        CHECK_EQ(findActiveWordIndex(tokens, 2), 0u);
        // Index 3 is the first glyph of the next word.
        CHECK_EQ(findActiveWordIndex(tokens, 3), 1u);
        CHECK_EQ(findActiveWordIndex(tokens, 5), 1u);
    });

    runner.add("word lane treats newlines and repeated spaces as separators", [] {
        const std::vector<std::string> chars =
            utf8::splitChars("one\n\ntwo   three");
        const std::vector<WordToken> tokens = splitWordTokens(chars);
        CHECK_EQ(tokens.size(), 3u);
        CHECK_EQ(tokenText(chars, tokens[0]), "one");
        CHECK_EQ(tokenText(chars, tokens[1]), "two");
        CHECK_EQ(tokenText(chars, tokens[2]), "three");
        // Cursor sitting on the first newline still belongs to "one".
        CHECK_EQ(findActiveWordIndex(tokens, 3), 0u);
        CHECK_EQ(findActiveWordIndex(tokens, 4), 0u);
        CHECK_EQ(findActiveWordIndex(tokens, 5), 1u);
    });

    runner.add("word lane token text preserves utf8 words", [] {
        const std::vector<std::string> chars =
            utf8::splitChars("caf\xc3\xa9 na\xc3\xafve");
        const std::vector<WordToken> tokens = splitWordTokens(chars);
        CHECK_EQ(tokens.size(), 2u);
        CHECK_EQ(tokens[0].end, 4u);
        CHECK_EQ(tokenText(chars, tokens[0]), "caf\xc3\xa9");
        CHECK_EQ(tokenText(chars, tokens[1]), "na\xc3\xafve");
    });

    runner.add("word lane active index handles empty tokens", [] {
        const std::vector<WordToken> tokens;
        CHECK_EQ(findActiveWordIndex(tokens, 0), 0u);
    });
}

}
