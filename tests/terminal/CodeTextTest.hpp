#pragma once

#include <string>
#include <vector>

#include "harness/TestRunner.hpp"
#include "input/utf8/Utf8.hpp"
#include "terminal/render/code/CodeLines.hpp"
#include "terminal/render/code/CodeWrapping.hpp"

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

    runner.add("code rows wrap and reserve a cell for the newline marker", [] {
        const std::vector<std::string> chars =
            utf8::splitChars("abcdefgh\nxy");
        const std::vector<render::CodeLine> lines =
            render::splitCodeLines(chars);
        const std::vector<render::CodeRow> rows =
            render::buildCodeRows(chars, lines, 4);
        // Line 0 needs newline space, so width 4 wraps at 3 content chars.
        CHECK_EQ(rows.size(), 4u);
        CHECK_EQ(rows[0].start, 0u);
        CHECK_EQ(rows[0].end, 3u);
        CHECK_EQ(rows[0].newlineIndex, render::NO_NEWLINE);
        CHECK_EQ(rows[1].start, 3u);
        CHECK_EQ(rows[1].end, 6u);
        CHECK(rows[1].continuation);
        CHECK_EQ(rows[2].start, 6u);
        CHECK_EQ(rows[2].end, 8u);
        CHECK_EQ(rows[2].newlineIndex, 8u);
        CHECK(rows[2].continuation);
        // Last line has no newline, so it can use the full width.
        CHECK_EQ(rows[3].start, 9u);
        CHECK_EQ(rows[3].end, 11u);
        CHECK(!rows[3].continuation);
        CHECK_EQ(rows[3].newlineIndex, render::NO_NEWLINE);
    });

    runner.add("code active row follows cursor through wraps and newlines", [] {
        const std::vector<std::string> chars =
            utf8::splitChars("abcdefgh\nxy");
        const std::vector<render::CodeRow> rows = render::buildCodeRows(
            chars, render::splitCodeLines(chars), 4);
        CHECK_EQ(render::findActiveCodeRow(rows, 0), 0u);
        CHECK_EQ(render::findActiveCodeRow(rows, 2), 0u);
        CHECK_EQ(render::findActiveCodeRow(rows, 3), 1u);
        // Cursor on the newline stays on the line's final visual row.
        CHECK_EQ(render::findActiveCodeRow(rows, 8), 2u);
        CHECK_EQ(render::findActiveCodeRow(rows, 9), 3u);
        CHECK_EQ(render::findActiveCodeRow(rows, 11), 3u);
    });

    runner.add("code wrapping handles empty lines and utf8 chars", [] {
        const std::vector<std::string> chars = utf8::splitChars("\n");
        const std::vector<render::CodeRow> rows = render::buildCodeRows(
            chars, render::splitCodeLines(chars), 5);
        CHECK_EQ(rows.size(), 1u);
        CHECK_EQ(rows[0].start, 0u);
        CHECK_EQ(rows[0].end, 0u);
        CHECK_EQ(rows[0].newlineIndex, 0u);

        // Each UTF-8 codepoint occupies one wrapping slot, not its byte count.
        const std::vector<std::string> unicode = utf8::splitChars("ab\xc2\xb7" "cd");
        CHECK_EQ(unicode.size(), 5u);
        const std::vector<render::CodeRow> wrapped = render::buildCodeRows(
            unicode, render::splitCodeLines(unicode), 5);
        CHECK_EQ(wrapped.size(), 1u);
        CHECK_EQ(wrapped[0].end, 5u);
    });
}

}
