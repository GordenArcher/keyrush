#pragma once

#include <cstddef>
#include <iostream>
#include <string>

namespace render {

// Move home and clear each line instead of a full clear so the 30Hz timed
// countdown redraw does not blink the whole screen.
inline void beginFrame(std::string& out) { out += "\033[H"; }

// Emits the buffered frame in one write and clears below the last line so
// leftover glyphs from a longer previous frame disappear without a full clear.
inline void endFrame(std::string& out) {
    out += "\033[J";
    std::cout << out << std::flush;
}

inline void appendBlankLine(std::string& out) { out += "\033[K\n"; }

// Negative counts come from centering math on tiny terminals; guarding here
// keeps every caller from repeating the same clamp.
inline void appendSpaces(std::string& out, int count) {
    if (count > 0) out.append(static_cast<size_t>(count), ' ');
}

}
