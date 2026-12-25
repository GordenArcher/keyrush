#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>

#include "terminal/render/paint/Palette.hpp"

namespace render {

// Partial left-block glyphs give an eighth-of-a-cell resolution for smooth
// timed progress and WPM meter motion instead of jumping whole cells.
inline constexpr std::array<std::string_view, 8> PARTIAL_BLOCKS = {
    "", "\xe2\x96\x8f", "\xe2\x96\x8e", "\xe2\x96\x8d", "\xe2\x96\x8c",
    "\xe2\x96\x8b", "\xe2\x96\x8a", "\xe2\x96\x89"};

// Renders a fixed-width bar with partial cells at the leading edge. The eighths
// math lets the 30Hz timed redraw move visibly every frame even on a 36-cell
// bar, which whole-cell fills cannot do.
inline std::string buildSmoothBar(double ratio, int width,
                                  const char* fillColor,
                                  const char* trackColor) {
    const int safeWidth = std::max(1, width);
    const double clamped = std::clamp(ratio, 0.0, 1.0);
    const int eighths =
        static_cast<int>(std::llround(clamped * safeWidth * 8.0));
    const int full = eighths / 8;
    const int remainder = eighths % 8;
    std::string out;
    for (int i = 0; i < safeWidth; ++i) {
        if (i < full) {
            out += fillColor;
            out += "\xe2\x96\x88";
            out += COLOR_RESET;
        } else if (i == full && remainder > 0) {
            out += fillColor;
            out += PARTIAL_BLOCKS[static_cast<size_t>(remainder)];
            out += COLOR_RESET;
        } else {
            out += trackColor;
            out += "\xe2\x96\x91";
            out += COLOR_RESET;
        }
    }
    return out;
}

}
