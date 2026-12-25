#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "input/utf8/Utf8.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/paint/Palette.hpp"

namespace render {

constexpr int GHOST_LABEL_ROW = 2;
constexpr int GHOST_WORD_ROW = 3;

// Truncates by display cells rather than bytes so UTF-8 ghost words from
// custom text are not cut mid-codepoint on narrow ghost columns.
inline std::string fitPlain(const std::string& text, int width) {
    if (width <= 0) return "";
    const std::vector<std::string> chars = utf8::splitChars(text);
    if (static_cast<int>(chars.size()) <= width) return text;
    if (width == 1) return "\xe2\x80\xa6";
    std::string out;
    for (int i = 0; i < width - 1; ++i) out += chars[static_cast<size_t>(i)];
    out += "\xe2\x80\xa6";
    return out;
}

// Builds the left preview column. Alignment is right edge so the ghost word
// sits next to the hero word and the arrow label points into the spotlight.
// When there is no following word all rows stay blank so the empty column
// still reserves its width.
inline std::vector<std::string> buildGhostRows(const std::string& nextText,
                                               int ghostWidth) {
    std::vector<std::string> rows(LANE_ROWS, "");
    if (nextText.empty()) return rows;
    const auto rightAlign = [&](const std::string& styled, int visible) {
        return std::string(static_cast<size_t>(std::max(0, ghostWidth - visible)),
                           ' ') +
               styled;
    };
    rows[GHOST_LABEL_ROW] =
        rightAlign(std::string(COLOR_DIM) + "NEXT " + COLOR_RESET +
                       COLOR_ACCENT + "\xe2\x86\x92" + COLOR_RESET,
                   6);
    const std::string fitted = fitPlain(nextText, ghostWidth);
    rows[GHOST_WORD_ROW] = rightAlign(
        std::string(COLOR_GHOST) + fitted + COLOR_RESET,
        static_cast<int>(fitted.size()));
    return rows;
}

}
