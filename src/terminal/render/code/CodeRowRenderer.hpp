#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "terminal/render/code/CodeWrapping.hpp"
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

inline std::string codeTypedGlyph(const std::string& typedChar) {
    if (typedChar == " ") return CODE_SPACE_GLYPH;
    if (typedChar == "\n") return CODE_NEWLINE_GLYPH;
    return typedChar;
}

// Renders one visual code row with gutter, line number, active-line focus, and
// per-character typing states. paneWidth is the exact visible width including
// gutter so the caller can concatenate columns without measuring ANSI bytes.
// Characters are compared as full UTF-8 strings so non-ASCII source glyphs
// count as one cell state just like ASCII symbols.
inline std::string buildCodeRow(const std::vector<std::string>& chars,
                                const CodeRow& row, bool activeLine,
                                const std::vector<std::string>& typed,
                                size_t cursor, int paneWidth, int digits) {
    const int gutterWidth = digits + 3;
    std::string out;
    if (!row.continuation) {
        const std::string number = std::to_string(row.lineIndex + 1);
        appendSpaces(out, digits - static_cast<int>(number.size()));
        out += activeLine ? COLOR_ACCENT_BOLD : COLOR_DIM;
        out += number;
        out += COLOR_RESET;
    } else {
        appendSpaces(out, digits);
    }
    out += ' ';
    out += COLOR_DIM;
    out += "\xe2\x94\x82";
    out += COLOR_RESET;
    out += ' ';

    int cellsUsed = 0;
    const auto appendTypedCell = [&](size_t index) {
        const std::string expectedGlyph = codeExpectedGlyph(chars[index]);
        if (index < cursor) {
            const bool haveTyped = index < typed.size();
            const bool ok = haveTyped && typed[index] == chars[index];
            if (ok) {
                out += activeLine ? COLOR_TEXT_BOLD : COLOR_TEXT;
                out += expectedGlyph;
            } else {
                out += COLOR_ERROR_BOLD;
                out += haveTyped ? codeTypedGlyph(typed[index]) : expectedGlyph;
            }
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

    for (size_t i = row.start; i < row.end; ++i) {
        appendTypedCell(i);
    }
    if (row.newlineIndex != NO_NEWLINE) {
        appendTypedCell(row.newlineIndex);
    }

    const int contentWidth = std::max(1, paneWidth - gutterWidth);
    appendSpaces(out, contentWidth - cellsUsed);
    return out;
}

}
