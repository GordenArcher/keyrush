#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/chrome/Header.hpp"
#include "terminal/render/chrome/Hint.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/hero/ActiveWord.hpp"
#include "terminal/render/hero/GhostWord.hpp"
#include "terminal/render/lane/WordLane.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/options/RenderOptions.hpp"
#include "terminal/render/telemetry/ProgressLane.hpp"
#include "terminal/render/telemetry/TelemetryRail.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// Active Spotlight Lane view: brand strip, centered 3-column lane (ghost next
// word, bold hero word, telemetry), progress pips/bar, and anchored hint.
// This function only composes the capability pieces; each column owns its own
// width contract so lanes stay aligned even when content lengths change.
inline void drawActive(std::string& out, const GameState& game,
                       const TerminalSize& size, GameState::TimePoint now,
                       const RenderOptions& options) {
    const LaneLayout lane = laneLayout(size.cols);
    const std::vector<WordToken> tokens = splitWordTokens(game.text());
    const size_t activeIndex =
        findActiveWordIndex(tokens, game.typed().size());
    const bool hasNext = activeIndex + 1 < tokens.size();
    const std::string nextText =
        hasNext ? tokenText(game.text(), tokens[activeIndex + 1]) : "";

    const std::vector<std::string> ghostRows =
        buildGhostRows(nextText, lane.ghostWidth);
    const std::vector<std::string> telemetryRows =
        buildTelemetryRows(game, now, lane.telemetryWidth);
    std::vector<std::string> centerRows(
        LANE_ROWS, std::string(static_cast<size_t>(lane.centerWidth), ' '));
    if (activeIndex < tokens.size()) {
        centerRows = buildActiveRows(game.text(), tokens[activeIndex],
                                     game.typed(), lane.centerWidth);
    }

    const int contentRows = LANE_ROWS + SECTION_GAP_ROWS + PROGRESS_ROWS;
    const int centeredArea =
        std::max(1, size.rows - TOP_BRAND_ROWS - BOTTOM_HINT_ROWS);
    const int topPad = verticalTopPadding(centeredArea, contentRows);

    appendHeader(out, game, options, size.cols);
    for (int i = 0; i < topPad; ++i) appendBlankLine(out);

    for (int row = 0; row < LANE_ROWS; ++row) {
        appendSpaces(out, lane.laneLeft);
        out += ghostRows[row];
        appendSpaces(out, lane.gap);
        out += centerRows[row];
        appendSpaces(out, lane.gap);
        out += telemetryRows[row];
        out += "\033[K\n";
    }

    for (int i = 0; i < SECTION_GAP_ROWS; ++i) appendBlankLine(out);
    appendSpaces(out, lane.laneLeft);
    out += buildProgressRow(game, tokens, activeIndex, now, lane);
    out += "\033[K\n";

    // Hint anchors to the last row; never emit a newline on the final terminal
    // row or the alternate screen scrolls and breaks the vertical layout.
    const int drawnRows = TOP_BRAND_ROWS + topPad + contentRows;
    const int hintRow = size.rows - BOTTOM_HINT_ROWS;
    for (int row = drawnRows; row < hintRow; ++row) appendBlankLine(out);
    if (drawnRows <= hintRow) {
        int hintWidth = 0;
        const std::string hint = buildHint(lane.laneWidth, hintWidth);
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
