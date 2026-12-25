#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "game/state/GameState.hpp"
#include "input/utf8/Utf8.hpp"
#include "terminal/render/chrome/Header.hpp"
#include "terminal/render/chrome/Hint.hpp"
#include "terminal/render/code/CodeLines.hpp"
#include "terminal/render/code/CodeRowRenderer.hpp"
#include "terminal/render/code/CodeWrapping.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/options/RenderOptions.hpp"
#include "terminal/render/telemetry/ProgressLane.hpp"
#include "terminal/render/telemetry/TelemetryRail.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

constexpr int CODE_MAX_VISIBLE_ROWS = 10;

// Code mode Spotlight Lane: the left ghost and hero word are replaced by a
// code viewport spanning both columns, while the telemetry rail stays on the
// right and the progress/hint rows keep the same anchor logic as word mode.
// The viewport follows the active visual row so long files scroll naturally.
inline void drawCode(std::string& out, const GameState& game,
                     const TerminalSize& size, GameState::TimePoint now,
                     const RenderOptions& options) {
    const LaneLayout lane = laneLayout(size.cols);
    const int codePaneWidth = std::max(
        1, lane.laneWidth - lane.telemetryWidth - lane.gap);

    // Decode to codepoints once so line/row indices match the game's typed
    // character entries even when the source contains UTF-8 glyphs.
    const std::vector<std::string> chars = utf8::splitChars(game.text());
    const std::vector<CodeLine> lines = splitCodeLines(chars);
    const int totalLines = std::max(1, static_cast<int>(lines.size()));
    const int digits = digitsForLineCount(lines.size());
    const int gutterWidth = digits + 3;
    const int contentWidth = std::max(1, codePaneWidth - gutterWidth);
    const std::vector<CodeRow> rows =
        buildCodeRows(chars, lines, contentWidth);

    const size_t cursor = game.typed().size();
    const size_t cursorLine = findCursorLine(lines, cursor);
    const size_t activeRow = findActiveCodeRow(rows, cursor);

    const int fixedRows = TOP_BRAND_ROWS + BOTTOM_HINT_ROWS +
                          SECTION_GAP_ROWS + PROGRESS_ROWS;
    const int maxByScreen = std::max(1, size.rows - fixedRows);
    const int maxVisible = std::min(CODE_MAX_VISIBLE_ROWS, maxByScreen);
    const int visibleRows =
        std::max(1, std::min(static_cast<int>(rows.size()), maxVisible));
    const int maxStart =
        std::max(0, static_cast<int>(rows.size()) - visibleRows);
    // Keep the active row near the vertical middle so upcoming code gives
    // context ahead of the cursor instead of leaving a mostly empty viewport.
    const int startRow = std::clamp(
        static_cast<int>(activeRow) - visibleRows / 2, 0, maxStart);

    std::vector<std::string> codeRows;
    codeRows.reserve(static_cast<size_t>(visibleRows));
    for (int i = 0; i < visibleRows; ++i) {
        const CodeRow& row = rows[static_cast<size_t>(startRow + i)];
        const bool activeLine = row.lineIndex == cursorLine;
        codeRows.push_back(buildCodeRow(chars, row, activeLine, game.typed(),
                                        cursor, codePaneWidth, digits));
    }

    const std::vector<std::string> telemetryRows =
        buildTelemetryRows(game, now, lane.telemetryWidth);
    const int laneHeight = std::max(visibleRows, TELEMETRY_HEIGHT);
    const int codeOffset = (laneHeight - visibleRows) / 2;
    const int telemetryOffset = (laneHeight - TELEMETRY_HEIGHT) / 2;
    const int contentRows = laneHeight + SECTION_GAP_ROWS + PROGRESS_ROWS;
    const int centeredArea =
        std::max(1, size.rows - TOP_BRAND_ROWS - BOTTOM_HINT_ROWS);
    const int topPad = verticalTopPadding(centeredArea, contentRows);

    appendHeader(out, game, options, size.cols);
    for (int i = 0; i < topPad; ++i) appendBlankLine(out);

    for (int row = 0; row < laneHeight; ++row) {
        appendSpaces(out, lane.laneLeft);
        const int codeIndex = row - codeOffset;
        if (codeIndex >= 0 && codeIndex < visibleRows) {
            out += codeRows[static_cast<size_t>(codeIndex)];
        } else {
            appendSpaces(out, codePaneWidth);
        }
        appendSpaces(out, lane.gap);
        const int telemetryIndex = row - telemetryOffset;
        if (telemetryIndex >= 0 && telemetryIndex < TELEMETRY_HEIGHT) {
            out += telemetryRows[static_cast<size_t>(telemetryIndex)];
        } else {
            appendSpaces(out, lane.telemetryWidth);
        }
        out += "\033[K\n";
    }

    for (int i = 0; i < SECTION_GAP_ROWS; ++i) appendBlankLine(out);
    appendSpaces(out, lane.laneLeft);
    out += buildCodeProgressRow(game, cursorLine,
                                static_cast<size_t>(totalLines), lane);
    out += "\033[K\n";

    appendBottomHint(out, size, lane, true, topPad, contentRows);
}

}
