#pragma once

#include <string>
#include <vector>

#include "harness/TestRunner.hpp"
#include "terminal/render/Wrap.hpp"

namespace wrap_test {

inline std::vector<std::string> wrappedPieces(const std::string& text, int width) {
    std::vector<std::string> pieces;
    for (const TextLine& line : wrapText(text, width)) {
        pieces.push_back(text.substr(line.start, line.end - line.start));
    }
    return pieces;
}

inline void registerTests(TestRunner& runner) {
    runner.add("wrap keeps trailing space at end of line", [] {
        const std::vector<std::string> pieces =
            wrappedPieces("hello world foo", 10);
        CHECK_EQ(pieces.size(), 2u);
        CHECK_EQ(pieces[0], "hello ");
        CHECK_EQ(pieces[1], "world foo");
    });

    runner.add("wrap fits exact width", [] {
        const std::vector<std::string> pieces = wrappedPieces("abc def", 7);
        CHECK_EQ(pieces.size(), 1u);
        CHECK_EQ(pieces[0], "abc def");
    });

    runner.add("wrap covers every character in order", [] {
        const std::string text = "one two three four five six seven eight nine ten";
        const std::vector<TextLine> lines = wrapText(text, 12);
        CHECK(!lines.empty());
        size_t expectedStart = 0;
        for (const TextLine& line : lines) {
            CHECK_EQ(line.start, expectedStart);
            CHECK(line.end > line.start);
            CHECK(line.end <= text.size());
            expectedStart = line.end;
        }
        CHECK_EQ(expectedStart, text.size());
    });

    runner.add("wrap handles empty text", [] {
        CHECK(wrapText("", 10).empty());
    });
}

}
