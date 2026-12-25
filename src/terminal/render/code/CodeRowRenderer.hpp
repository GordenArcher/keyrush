#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "terminal/render/code/CodeLines.hpp"
#include "terminal/render/code/CodeWindow.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/paint/Palette.hpp"

namespace render {

// Spaces are rendered as visible dots so indentation can be counted while
// typing; newlines get an Enter marker at the end of their physical line.
constexpr const char* CODE_SPACE_GLYPH = "\xc2\xb7";
constexpr const char* CODE_NEWLINE_GLYPH = "\xe2\x86\xb5";

inline std::string codeExpectedGlyph(const std::string& ch) {
    if (ch == " ") return CODE_SPACE_GLYPH;
    if (ch == "\n") return CODE_NEWLINE_GLYPH;
    return ch;
}

// Renders one physical source line with gutter, line number, active-line focus,
// and per-character typing states. Long lines are intentionally not wrapped:
// the active line scrolls horizontally around the cursor using
// codeHorizontalOffset so file line breaks stay exactly as written. paneWidth is
// the exact visible width including gutter so callers can concatenate columns
// without measuring ANSI bytes.
inline std::string buildCodeLineRow(const std::vector<std::string>& chars,
                                    const CodeLine& line, size_t lineIndex,
                                    bool activeLine,
                                    const std::vector<std::string>& typed,
                                    size_t cursor, int paneWidth, int digits) {
    const int gutterWidth = digits + 3;
    std::string out;
    const std::string number = std::to_string(lineIndex + 1);
    appendSpaces(out, digits - static_cast<int>(number.size()));
    out += activeLine ? COLOR_ACCENT_BOLD : COLOR_DIM;
    out += number;
    out += COLOR_RESET;
    out += ' ';
    out += COLOR_DIM;
    out += "\xe2\x94\x82";
    out += COLOR_RESET;
    out += ' ';

    const bool hasNewline =
        line.end < chars.size() && chars[line.end] == "\n";
    const int availableWidth = std::max(1, paneWidth - gutterWidth);
    const int contentCapacity =
        std::max(1, availableWidth - (hasNewline ? 1 : 0));
    const size_t lineLength = line.end - line.start;
    const size_t cursorColumn =
        cursor >= line.start ? cursor - line.start : 0;
    const int offset =
        activeLine ? codeHorizontalOffset(lineLength, cursorColumn,
                                          contentCapacity)
                   : 0;

    int cellsUsed = 0;
    const auto appendTypedCell = [&](size_t index) {
        const std::string expectedGlyph = codeExpectedGlyph(chars[index]);
        if (index < cursor) {
            const bool haveTyped = index < typed.size();
            const bool ok = haveTyped && typed[index] == chars[index];
            if (ok) {
                // Correct code characters share the same green success state
                // as the word lane, with bold kept for the active line.
                out += activeLine ? COLOR_SUCCESS_BOLD : COLOR_SUCCESS;
            } else {
                // Keep the expected symbol on screen in coral so code targets
                // like braces and operators stay visible while fixing them.
                out += COLOR_ERROR_BOLD;
            }
            out += expectedGlyph;
            out += COLOR_RESET;
        } else if (index == cursor) {
            out += COLOR_CURSOR;
            out += expectedGlyph;
            out += COLOR_RESET;
        } else {
            out += activeLine ? COLOR_MID : COLOR_DIM;
            out += expectedGlyph;
            out += COLOR_RESET;
        }
        ++cellsUsed;
    };

    const size_t windowStart =
        line.start + std::min(lineLength, static_cast<size_t>(offset));
    const size_t windowEnd = std::min(
        line.end, windowStart + static_cast<size_t>(contentCapacity));
    for (size_t i = windowStart; i < windowEnd; ++i) {
        appendTypedCell(i);
    }
    if (hasNewline) {
        appendTypedCell(line.end);
    } else if (lineLength > static_cast<size_t>(contentCapacity)) {
        // Keep a clipped indicator when an inactive long line has more text
        // past the right edge; active lines scroll instead.
        if (cellsUsed < contentCapacity) {
            out += COLOR_DIM;
            out += "\xe2\x80\xa6";
            out += COLOR_RESET;
            ++cellsUsed;
        }
    }

    const int contentWidth = availableWidth;
    appendSpaces(out, contentWidth - cellsUsed);
    return out;
}

}
