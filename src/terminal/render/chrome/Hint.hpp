#pragma once

#include <string>
#include <string_view>

#include "terminal/render/paint/Palette.hpp"

namespace render {

// Fixed visible widths of the full and short hint variants. Keeping them as
// constants makes the lane-width checks below readable and catches accidental
// text edits that would overflow the centered hint row.
constexpr int FULL_HINT_MIN_WIDTH = 38;
constexpr int SHORT_HINT_MIN_WIDTH = 22;

// Centers itself via the caller's padding calculation. Narrow terminals get a
// cut-down hint that still exposes restart and quit.
inline std::string buildHint(int laneWidth, int& visibleWidth) {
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

    appendPart("tab", "restart", true);
    if (full) appendPart("backspace", "fix", false);
    appendPart("esc", "quit", false);
    visibleWidth = width;
    return out;
}

}
