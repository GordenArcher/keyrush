#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/lane/WordLane.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/paint/Palette.hpp"

namespace render {

constexpr int ACTIVE_TEXT_ROW = 3;

// Builds the center column rows for the hero word using normal terminal glyphs.
// A pixel-font version was removed because half-block gaps and cell aspect made
// it unreadable in real terminals; bold spaced text stays crisp in every font.
// Spacing collapses automatically when the column is too narrow for 2n+1 cells.
// Characters are full UTF-8 strings so custom prose and poems align with the
// character-indexed typed entries.
inline std::vector<std::string> buildActiveRows(
    const std::vector<std::string>& chars, const WordToken& token,
    const std::vector<std::string>& typed, int centerWidth) {
    std::vector<std::string> rows(
        LANE_ROWS, std::string(static_cast<size_t>(centerWidth), ' '));
    const size_t cursor = typed.size();
    const size_t charCount = token.end - token.start;
    if (charCount == 0) return rows;

    const bool spaced = centerWidth >= static_cast<int>(2 * charCount + 1);
    const int wordWidth = spaced ? static_cast<int>(2 * charCount + 1)
                                 : static_cast<int>(charCount + 1);
    const int leftPad = std::max(0, (centerWidth - wordWidth) / 2);
    const int rightPad = std::max(0, centerWidth - leftPad - wordWidth);

    std::string row;
    appendSpaces(row, leftPad);
    for (size_t i = 0; i < charCount; ++i) {
        const size_t globalIndex = token.start + i;
        const std::string& expected = chars[globalIndex];
        const char* fg = COLOR_MID;
        if (globalIndex < cursor) {
            const bool ok =
                globalIndex < typed.size() && typed[globalIndex] == expected;
            // Keep the expected glyph visible and color it coral on a mistake;
            // replacing it with the typed glyph would hide which symbol the
            // player still needs to correct. Correct keys turn green so the
            // completed prefix reads as progress at a glance.
            fg = ok ? COLOR_SUCCESS_BOLD : COLOR_ERROR_BOLD;
        } else if (globalIndex == cursor) {
            fg = COLOR_CURSOR;
        }
        row += fg;
        row += expected;
        row += COLOR_RESET;
        if (spaced) row += ' ';
    }
    // The separator after a word can be a space or newline (custom poems);
    // show the newline marker when Enter is the next expected key.
    if (cursor >= token.end) {
        const std::string separator =
            cursor < chars.size() && chars[cursor] == "\n" ? "\xe2\x86\xb5" : " ";
        row += COLOR_CURSOR;
        row += separator;
        row += COLOR_RESET;
    } else {
        row += ' ';
    }
    appendSpaces(row, rightPad);
    rows[ACTIVE_TEXT_ROW] = std::move(row);
    return rows;
}

}
