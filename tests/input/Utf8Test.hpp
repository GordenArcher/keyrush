#pragma once

#include <string>
#include <vector>

#include "harness/TestRunner.hpp"
#include "input/utf8/Utf8.hpp"

inline void registerUtf8Tests(TestRunner& runner) {
    runner.add("utf8 sequence lengths", [] {
        CHECK_EQ(utf8::sequenceLength('a'), 1);
        CHECK_EQ(utf8::sequenceLength(0xC3), 2);
        CHECK_EQ(utf8::sequenceLength(0xE2), 3);
        CHECK_EQ(utf8::sequenceLength(0xF0), 4);
        CHECK_EQ(utf8::sequenceLength(0x80), 0);
        CHECK_EQ(utf8::sequenceLength(0xFF), 0);
    });

    runner.add("utf8 continuation bytes", [] {
        CHECK(utf8::isContinuation(0x80));
        CHECK(utf8::isContinuation(0xBF));
        CHECK(!utf8::isContinuation(0x7F));
        CHECK(!utf8::isContinuation(0xC2));
    });

    runner.add("utf8 splits text into codepoint strings", [] {
        const std::vector<std::string> chars =
            utf8::splitChars("a\xc3\xa9\xc2\xb7\xe2\x86\xb5z");
        CHECK_EQ(chars.size(), 5u);
        CHECK_EQ(chars[0], "a");
        CHECK_EQ(chars[1], "\xc3\xa9");
        CHECK_EQ(chars[2], "\xc2\xb7");
        CHECK_EQ(chars[3], "\xe2\x86\xb5");
        CHECK_EQ(chars[4], "z");
        CHECK(utf8::splitChars("").empty());
    });
}
