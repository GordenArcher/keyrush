#pragma once

#include <algorithm>

namespace render {

// Screen row accounting. The centered block is 6 hero-sized rows, one gap,
// then the pips/progress row; brand and hint stay pinned to top and bottom.
constexpr int TOP_BRAND_ROWS = 1;
constexpr int BOTTOM_HINT_ROWS = 1;
constexpr int LANE_ROWS = 6;
constexpr int SECTION_GAP_ROWS = 1;
constexpr int PROGRESS_ROWS = 1;

constexpr int HORIZONTAL_PADDING = 3;
constexpr int PADDING_SHRINK_DIVISOR = 6;
constexpr int MAX_LANE_WIDTH = 100;
constexpr int MIN_GHOST_WIDTH = 8;
constexpr int MAX_GHOST_WIDTH = 14;
constexpr int MIN_TELEMETRY_WIDTH = 14;
constexpr int MAX_TELEMETRY_WIDTH = 20;
constexpr int MIN_CENTER_WIDTH = 8;
constexpr int WIDE_LANE_GAP = 3;
constexpr int NARROW_LANE_GAP = 1;
constexpr int WIDE_LANE_THRESHOLD = 80;

constexpr int MAX_PROGRESS_BAR = 36;
constexpr int MIN_PROGRESS_BAR = 8;
constexpr int PROGRESS_BAR_MARGIN = 4;

struct LaneLayout {
    int laneLeft = 0;
    int laneWidth = 0;
    int ghostWidth = 0;
    int centerWidth = 0;
    int telemetryWidth = 0;
    int gap = 0;
};

// Small pure layout helpers stay separated from escape emission so the math
// can be tested without a pseudo terminal.
inline int verticalTopPadding(int terminalRows, int contentRows) {
    if (contentRows <= 0 || terminalRows <= contentRows) return 0;
    return (terminalRows - contentRows) / 2;
}

inline int horizontalPadding(int terminalCols) {
    const int available = std::max(0, terminalCols - 1);
    return std::min(HORIZONTAL_PADDING, available / PADDING_SHRINK_DIVISOR);
}

// Resolves the three-column Spotlight Lane grid. Wide terminals cap the lane
// width and center it; narrow ones shrink the ghost and telemetry columns so
// the hero word still keeps a usable center column.
inline LaneLayout laneLayout(int terminalCols) {
    const int margin = horizontalPadding(terminalCols);
    const int usable = std::max(1, terminalCols - 2 * margin - 1);
    const int laneWidth = std::min(MAX_LANE_WIDTH, usable);
    const int laneLeft = margin + (usable - laneWidth) / 2;

    int ghostWidth = std::clamp(laneWidth / 6, MIN_GHOST_WIDTH, MAX_GHOST_WIDTH);
    int telemetryWidth =
        std::clamp(laneWidth / 5, MIN_TELEMETRY_WIDTH, MAX_TELEMETRY_WIDTH);
    int gap = laneWidth >= WIDE_LANE_THRESHOLD ? WIDE_LANE_GAP : NARROW_LANE_GAP;

    if (ghostWidth + telemetryWidth + 2 * gap + MIN_CENTER_WIDTH > laneWidth) {
        gap = 0;
        const int remaining = std::max(1, laneWidth - MIN_CENTER_WIDTH);
        ghostWidth = std::min(ghostWidth, remaining / 2);
        telemetryWidth = std::min(telemetryWidth, remaining - ghostWidth);
    }
    const int centerWidth = std::max(
        1, laneWidth - ghostWidth - telemetryWidth - 2 * gap);
    return LaneLayout{laneLeft, laneWidth, ghostWidth, centerWidth,
                      telemetryWidth, gap};
}

// Clamps the timed bar width between a readable minimum and aesthetic maximum
// while keeping it inside the lane on small terminals.
inline int progressBarWidth(int contentWidth) {
    const int safeWidth = std::max(1, contentWidth);
    const int upper = std::min(MAX_PROGRESS_BAR, safeWidth);
    const int lower = std::min(MIN_PROGRESS_BAR, upper);
    return std::clamp(safeWidth - PROGRESS_BAR_MARGIN, lower, upper);
}

}
