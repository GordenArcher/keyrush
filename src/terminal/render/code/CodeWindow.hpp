#pragma once

#include <algorithm>
#include <cstddef>

namespace render {

struct CodeViewport {
    int startLine = 0;
    int visibleLines = 0;
};

// Vertical window for code mode. Visible lines cap at maxVisible; the active
// line stays near the middle so upcoming code gives context ahead of the cursor
// instead of leaving a mostly empty viewport. This is the scrolling behaviour
// that lets long files be typed one screen at a time.
inline CodeViewport codeViewport(size_t totalLines, size_t cursorLine,
                                 int maxVisible) {
    const int total = std::max(1, static_cast<int>(totalLines));
    const int visible = std::max(1, std::min(total, std::max(1, maxVisible)));
    const int maxStart = std::max(0, total - visible);
    const int desired =
        static_cast<int>(cursorLine) - visible / 2;
    const int start = std::clamp(desired, 0, maxStart);
    return CodeViewport{start, visible};
}

// Horizontal window for one physical code line when line breaks are preserved
// and long lines must scroll instead of wrapping. Cursor column equal to the
// line length means the cursor is sitting on the trailing newline marker; scroll
// to the end of the line so that marker stays visible.
inline int codeHorizontalOffset(size_t lineLength, size_t cursorColumn,
                                int contentCapacity) {
    const int capacity = std::max(1, contentCapacity);
    if (lineLength <= static_cast<size_t>(capacity)) return 0;
    const size_t maxOffset =
        lineLength - static_cast<size_t>(capacity);
    if (cursorColumn >= lineLength) return static_cast<int>(maxOffset);
    const size_t desired =
        cursorColumn >= static_cast<size_t>(capacity)
            ? cursorColumn - static_cast<size_t>(capacity) + 1
            : 0;
    return static_cast<int>(std::min(desired, maxOffset));
}

}
