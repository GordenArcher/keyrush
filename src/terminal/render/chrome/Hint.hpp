#pragma once

#include <algorithm>
#include <string>
#include <string_view>

#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/paint/Palette.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// Fixed visible widths of the full and short hint variants. Keeping them as
// constants makes the lane-width checks below readable and catches accidental
// text edits that would overflow the centered hint row.
constexpr int FULL_HINT_MIN_WIDTH = 39;
constexpr int SHORT_HINT_MIN_WIDTH = 23;

// Centers itself via the caller's padding calculation. Narrow terminals get a
// cut-down hint that still exposes the primary mode-specific key and quit.
inline std::string buildHint(int laneWidth, bool codeMode, int& visibleWidth) {
    visibleWidth = 0;
    const bool full = laneWidth >= FULL_HINT_MIN_WIDTH;
    if (!full && laneWidth < SHORT_HINT_MIN_WIDTH) return "";

    std::string out;
    int width = 0;
    const auto appendPart = [&](std::string_view key, std::string_view label,
                                bool first) {
        if (!first) {
            out += "   ";
            width += 3;
        }
        out += COLOR_TEXT_BOLD;
        out += key;
        out += COLOR_RESET;
        out += ' ';
        out += COLOR_DIM;
        out += label;
        out += COLOR_RESET;
        width += static_cast<int>(key.size()) + 1 +
                 static_cast<int>(label.size());
    };

    if (codeMode) {
        appendPart("enter", "indent", true);
    } else {
        appendPart("tab", "restart", true);
    }
    if (full) appendPart("backspace", "fix", false);
    appendPart("esc", "quit", false);
    visibleWidth = width;
    return out;
}

// Shared bottom-anchor step for active word and code views. It clears rows
// between the centered block and the hint, then writes the hint on the final
// terminal row without a trailing newline so the alternate screen cannot
// scroll and shift the whole layout up by one line.
inline void appendBottomHint(std::string& out, const TerminalSize& size,
                             const LaneLayout& lane, bool codeMode, int topPad,
                             int contentRows) {
    const int drawnRows = TOP_BRAND_ROWS + topPad + contentRows;
    const int hintRow = size.rows - BOTTOM_HINT_ROWS;
    for (int row = drawnRows; row < hintRow; ++row) appendBlankLine(out);
    if (drawnRows <= hintRow) {
        int hintWidth = 0;
        const std::string hint = buildHint(lane.laneWidth, codeMode, hintWidth);
        if (!hint.empty()) {
            appendSpaces(out,
                         lane.laneLeft +
                             std::max(0, (lane.laneWidth - hintWidth) / 2));
            out += hint;
        }
        out += "\033[K";
    }
}

}
