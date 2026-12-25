#pragma once

#include <string>
#include <vector>

#include "harness/TestRunner.hpp"
#include "input/utf8/Utf8.hpp"
#include "terminal/render/code/CodeLines.hpp"
#include "terminal/render/code/CodeWindow.hpp"

namespace code_text_test {

inline void registerTests(TestRunner& runner) {
    runner.add("code lines split with newline markers", [] {
        const std::vector<std::string> chars = utf8::splitChars("a\nbb\n");
        const std::vector<render::CodeLine> lines =
            render::splitCodeLines(chars);
        CHECK_EQ(lines.size(), 2u);
        CHECK_EQ(lines[0].start, 0u);
        CHECK_EQ(lines[0].end, 1u);
        CHECK_EQ(lines[1].start, 2u);
        CHECK_EQ(lines[1].end, 4u);
        CHECK(render::splitCodeLines({}).empty());
    });

    runner.add("code cursor line keeps newline on current line", [] {
        const std::vector<std::string> chars = utf8::splitChars("ab\ncd");
        const std::vector<render::CodeLine> lines =
            render::splitCodeLines(chars);
        CHECK_EQ(render::findCursorLine(lines, 0), 0u);
        CHECK_EQ(render::findCursorLine(lines, 1), 0u);
        // Index 2 is the newline after the first line.
        CHECK_EQ(render::findCursorLine(lines, 2), 0u);
        CHECK_EQ(render::findCursorLine(lines, 3), 1u);
        CHECK_EQ(render::findCursorLine(lines, 5), 1u);
    });

    runner.add("code gutter digits scale with line count", [] {
        CHECK_EQ(render::digitsForLineCount(1), 1);
        CHECK_EQ(render::digitsForLineCount(9), 1);
        CHECK_EQ(render::digitsForLineCount(10), 2);
        CHECK_EQ(render::digitsForLineCount(99), 2);
        CHECK_EQ(render::digitsForLineCount(100), 3);
    });

    runner.add("code viewport scrolls vertically around active line", [] {
        // Short file shows all lines from the top.
        const render::CodeViewport shortView =
            render::codeViewport(3, 0, 10);
        CHECK_EQ(shortView.startLine, 0);
        CHECK_EQ(shortView.visibleLines, 3);

        // Long file keeps active line near the middle and clamps at ends.
        const render::CodeViewport middle =
            render::codeViewport(40, 20, 10);
        CHECK_EQ(middle.visibleLines, 10);
        CHECK_EQ(middle.startLine, 15);
        const render::CodeViewport bottom =
            render::codeViewport(40, 39, 10);
        CHECK_EQ(bottom.startLine, 30);
        const render::CodeViewport top = render::codeViewport(40, 0, 10);
        CHECK_EQ(top.startLine, 0);

        // Visible lines never exceed the screen budget.
        const render::CodeViewport tiny =
            render::codeViewport(40, 20, 4);
        CHECK_EQ(tiny.visibleLines, 4);
    });

    runner.add("code long lines scroll horizontally around cursor", [] {
        // Fits without scrolling.
        CHECK_EQ(render::codeHorizontalOffset(10, 5, 12), 0);
        // Cursor still inside initial window.
        CHECK_EQ(render::codeHorizontalOffset(30, 4, 10), 0);
        // Cursor at last visible cell before scrolling starts.
        CHECK_EQ(render::codeHorizontalOffset(30, 9, 10), 0);
        // Cursor just past the window scrolls one column to keep it visible.
        CHECK_EQ(render::codeHorizontalOffset(30, 10, 10), 1);
        CHECK_EQ(render::codeHorizontalOffset(30, 20, 10), 11);
        // Cursor on the trailing newline marker scrolls to line end.
        CHECK_EQ(render::codeHorizontalOffset(30, 30, 10), 20);
        // Cursor index equal to line length means newline cell.
        CHECK_EQ(render::codeHorizontalOffset(30, 30, 5), 25);
    });
}

}
