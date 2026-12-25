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
inline std::vector<std::string> buildActiveRows(
    const std::string& text, const WordToken& token,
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
        const char expected = text[globalIndex];
        std::string glyph(1, expected);
        const char* fg = COLOR_MID;
        if (globalIndex < cursor) {
            const bool ok =
                globalIndex < typed.size() && typed[globalIndex].size() == 1 &&
                typed[globalIndex][0] == expected;
            if (ok) {
                fg = COLOR_TEXT_BOLD;
            } else {
                // Show the actual typed glyph in coral so a wrong key is
                // visible immediately; backspace restores the expected glyph.
                fg = COLOR_ERROR_BOLD;
                if (globalIndex < typed.size()) glyph = typed[globalIndex];
            }
        } else if (globalIndex == cursor) {
            fg = COLOR_CURSOR;
        }
        row += fg;
        row += glyph;
        row += COLOR_RESET;
        if (spaced) row += ' ';
    }
    // Trailing cursor space mirrors the browser lane's caret on the separator
    // cell after the last letter.
    if (cursor >= token.end) {
        row += COLOR_CURSOR;
        row += ' ';
        row += COLOR_RESET;
    } else {
        row += ' ';
    }
    appendSpaces(row, rightPad);
    rows[ACTIVE_TEXT_ROW] = std::move(row);
    return rows;
}

}
