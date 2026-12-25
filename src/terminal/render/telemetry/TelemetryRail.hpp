#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/format/Format.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/paint/Palette.hpp"
#include "terminal/render/paint/SmoothBar.hpp"

namespace render {

// Five rows: WPM label, WPM value, smooth meter, ACC, TIME/LEFT. Views place
// this fixed block themselves so active and code layouts can center it.
constexpr int TELEMETRY_HEIGHT = 5;
constexpr int MAX_METER_WPM = 120;
constexpr double TIMED_WARNING_SECONDS = 5.0;

// Wraps one telemetry row in the vertical rail border. Visible width is tracked
// by the caller because styled content carries ANSI bytes; padding uses the
// visible cell count instead of string length.
inline std::string buildTelemetryRow(const std::string& content,
                                     int visibleWidth, int telemetryWidth) {
    std::string out = std::string(COLOR_DIM) + "\xe2\x94\x82" + COLOR_RESET + " ";
    out += content;
    appendSpaces(out, telemetryWidth - 2 - visibleWidth);
    return out;
}

// Builds the right telemetry rail: WPM label/value with smooth meter, then ACC
// and TIME/LEFT. Timed countdown turns coral near the deadline so urgency is
// visible from the corner of the eye without interrupting typing.
inline std::vector<std::string> buildTelemetryRows(
    const GameState& game, GameState::TimePoint now, int telemetryWidth) {
    std::vector<std::string> rows(TELEMETRY_HEIGHT, "");
    const int contentWidth = std::max(1, telemetryWidth - 2);
    const double wpmValue = game.wpm(now);
    const std::string wpmText =
        std::to_string(static_cast<int>(std::llround(wpmValue)));

    rows[0] = buildTelemetryRow(
        std::string(COLOR_DIM) + "WPM" + COLOR_RESET, 3, telemetryWidth);
    rows[1] = buildTelemetryRow(
        std::string(COLOR_TEXT_BOLD) + wpmText + COLOR_RESET,
        static_cast<int>(wpmText.size()), telemetryWidth);

    const int barWidth = std::clamp(contentWidth, 6, 12);
    const double ratio = std::clamp(wpmValue / MAX_METER_WPM, 0.0, 1.0);
    rows[2] = buildTelemetryRow(
        buildSmoothBar(ratio, barWidth, COLOR_ACCENT, COLOR_DIM), barWidth,
        telemetryWidth);

    const double accuracyValue = game.keys() == 0 ? 100.0 : game.accuracy();
    const std::string accuracyText =
        std::to_string(static_cast<int>(std::llround(accuracyValue))) + "%";
    rows[3] = buildTelemetryRow(
        std::string(COLOR_DIM) + "ACC  " + COLOR_RESET + COLOR_TEXT_BOLD +
            accuracyText + COLOR_RESET,
        5 + static_cast<int>(accuracyText.size()), telemetryWidth);

    const bool isTimed = game.timed();
    const double timeValue =
        isTimed ? game.remainingSeconds(now) : game.elapsedSeconds(now);
    const std::string timeText = formatFixed(timeValue, 1) + "s";
    const bool warning = isTimed && game.started() && !game.finished() &&
                         timeValue <= TIMED_WARNING_SECONDS;
    const char* timeColor = warning ? COLOR_ERROR_BOLD : COLOR_TEXT_BOLD;
    rows[4] = buildTelemetryRow(
        std::string(COLOR_DIM) + (isTimed ? "LEFT " : "TIME ") + COLOR_RESET +
            timeColor + timeText + COLOR_RESET,
        5 + static_cast<int>(timeText.size()), telemetryWidth);
    return rows;
}

}
