#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/lane/WordLane.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/paint/Palette.hpp"
#include "terminal/render/paint/SmoothBar.hpp"

namespace render {

constexpr int PIPS_MAX_WORDS = 40;
constexpr int COMPACT_BAR_MAX_WIDTH = 24;
constexpr int CODE_BAR_MAX_WIDTH = 30;

// Builds the progress row centered across the lane. Words mode uses pips that
// mark completed/active/upcoming words; past PIPS_MAX_WORDS or when pips do not
// fit, it falls back to a compact bar with an index. Timed mode always uses a
// smooth eighth-cell bar so the 30Hz redraw moves without stepping.
inline std::string buildProgressRow(const GameState& game,
                                    const std::vector<WordToken>& tokens,
                                    size_t activeIndex,
                                    GameState::TimePoint now,
                                    const LaneLayout& lane) {
    std::string content;
    int contentWidth = 0;

    if (game.timed()) {
        const int barWidth = progressBarWidth(lane.laneWidth);
        const double progress = game.durationSeconds() > 0.0
                                    ? game.elapsedSeconds(now) / game.durationSeconds()
                                    : 0.0;
        content = buildSmoothBar(progress, barWidth, COLOR_ACCENT, COLOR_DIM);
        contentWidth = barWidth;
    } else {
        const size_t count = tokens.size();
        if (count > 0 && count <= static_cast<size_t>(PIPS_MAX_WORDS) &&
            count <= static_cast<size_t>(lane.laneWidth)) {
            const bool spaced =
                static_cast<int>(count * 2 - 1) <= lane.laneWidth;
            for (size_t i = 0; i < count; ++i) {
                if (i < activeIndex) {
                    content += COLOR_DONE_PIP;
                } else if (i == activeIndex) {
                    content += COLOR_ACCENT_BOLD;
                } else {
                    content += COLOR_DIM;
                }
                content += "\xe2\x97\x8f";
                content += COLOR_RESET;
                contentWidth += 1;
                if (spaced && i + 1 < count) {
                    content += ' ';
                    contentWidth += 1;
                }
            }
        } else if (count > 0) {
            // Too many words for pips on this width; compact bar + count keeps
            // one row without wrapping or clipping the lane.
            const std::string label =
                " " + std::to_string(activeIndex) + "/" + std::to_string(count);
            const int barWidth = std::min(
                COMPACT_BAR_MAX_WIDTH,
                std::max(1, lane.laneWidth - static_cast<int>(label.size())));
            const double ratio = static_cast<double>(activeIndex) /
                                 static_cast<double>(count);
            content = buildSmoothBar(ratio, barWidth, COLOR_ACCENT, COLOR_DIM);
            content += std::string(COLOR_DIM) + label + COLOR_RESET;
            contentWidth = barWidth + static_cast<int>(label.size());
        }
    }

    const int leftPad =
        std::max(0, (lane.laneWidth - contentWidth) / 2);
    const int rightPad =
        std::max(0, lane.laneWidth - leftPad - contentWidth);
    return std::string(static_cast<size_t>(leftPad), ' ') + content +
           std::string(static_cast<size_t>(rightPad), ' ');
}

// Code mode tracks progress through the source file with a smooth bar plus a
// line counter so players know how far through the file they are.
inline std::string buildCodeProgressRow(const GameState& game,
                                        size_t currentLine, size_t totalLines,
                                        const LaneLayout& lane) {
    const size_t totalChars = std::max<size_t>(1, game.charCount());
    const double ratio = std::min(
        1.0, static_cast<double>(game.typed().size()) /
                 static_cast<double>(totalChars));
    const size_t shownLine = std::min(currentLine + 1, std::max<size_t>(1, totalLines));
    const std::string label =
        " " + std::to_string(shownLine) + "/" +
        std::to_string(std::max<size_t>(1, totalLines));
    const int barWidth = std::min(
        CODE_BAR_MAX_WIDTH,
        std::max(4, lane.laneWidth - static_cast<int>(label.size())));
    std::string content =
        buildSmoothBar(ratio, barWidth, COLOR_ACCENT, COLOR_DIM);
    content += std::string(COLOR_DIM) + label + COLOR_RESET;
    const int contentWidth = barWidth + static_cast<int>(label.size());
    const int leftPad = std::max(0, (lane.laneWidth - contentWidth) / 2);
    const int rightPad = std::max(0, lane.laneWidth - leftPad - contentWidth);
    return std::string(static_cast<size_t>(leftPad), ' ') + content +
           std::string(static_cast<size_t>(rightPad), ' ');
}

}
