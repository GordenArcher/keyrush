#pragma once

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
}
