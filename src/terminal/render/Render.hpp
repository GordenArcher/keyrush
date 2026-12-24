#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/WordLane.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// Truecolor ink/ember palette shared with the web UI so both surfaces read as
// the same product. Modern terminals support 24-bit SGR; older ones degrade
// gracefully by ignoring the color part.
constexpr const char* COLOR_RESET = "\033[0m";
constexpr const char* COLOR_DIM = "\033[38;2;91;95;106m";
constexpr const char* COLOR_GHOST = "\033[38;2;102;106;116m";
constexpr const char* COLOR_MID = "\033[38;2;155;157;163m";
constexpr const char* COLOR_ACCENT = "\033[38;2;245;196;81m";
constexpr const char* COLOR_ACCENT_BOLD = "\033[1;38;2;245;196;81m";
constexpr const char* COLOR_CURSOR = "\033[1;4;38;2;245;196;81m";
constexpr const char* COLOR_TEXT_BOLD = "\033[1;38;2;236;233;223m";
constexpr const char* COLOR_ERROR_BOLD = "\033[1;38;2;255;92;114m";
constexpr const char* COLOR_ACTIVE_UNTYPED = "\033[1;38;2;155;157;163m";
constexpr const char* COLOR_DONE_PIP = "\033[38;2;140;116;48m";
constexpr const char* HALO_INNER_BG = "\033[48;2;44;37;22m";
constexpr const char* HALO_OUTER_BG = "\033[48;2;30;27;21m";

// Lane row accounting. The centered block is 5 telemetry-sized rows, one gap,
// then the pips/progress row; brand and hint stay pinned to the top and bottom.
constexpr int TOP_BRAND_ROWS = 1;
constexpr int BOTTOM_HINT_ROWS = 1;
constexpr int LANE_ROWS = 5;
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
constexpr int MAX_METER_WPM = 120;
constexpr int HALO_SIDE_PAD = 3;
constexpr int PIPS_MAX_WORDS = 40;
constexpr int FULL_HINT_MIN_WIDTH = 47;
constexpr int SHORT_HINT_MIN_WIDTH = 31;
constexpr double TIMED_WARNING_SECONDS = 5.0;

// Presentation-only settings passed from main. Keeping them out of GameState
// means toggling halo never touches text, timer, or score.
struct RenderOptions {
    bool halo = true;
    bool punctuation = false;
    bool numbers = false;
};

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

// Move home and clear each line instead of a full clear so the 10Hz timed
// countdown redraw does not blink the whole screen.
inline void beginFrame(std::string& out) { out += "\033[H"; }

// Emits the buffered frame in one write and clears below the last line so
// leftover glyphs from a longer previous frame disappear without a full clear.
inline void endFrame(std::string& out) {
    out += "\033[J";
    std::cout << out << std::flush;
}

inline void appendBlankLine(std::string& out) { out += "\033[K\n"; }

inline void appendSpaces(std::string& out, int count) {
    if (count > 0) out.append(static_cast<size_t>(count), ' ');
}

inline std::string formatFixed(double value, int precision = 1) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

// Mode label tells the player whether the time readout counts down or up
// before they start typing.
inline std::string modeLabel(const GameState& game) {
    if (game.timed()) {
        return formatFixed(game.durationSeconds(), 0) + "s timed";
    }
    const int words = game.wordCount();
    return std::to_string(words) + (words == 1 ? " word" : " words");
}

// Word list comes from the same ASCII bank so character count equals byte
// count; truncation only needs to care about cells and one ellipsis glyph.
inline std::string fitPlain(const std::string& text, int width) {
    if (width <= 0) return "";
    if (static_cast<int>(text.size()) <= width) return text;
    if (width == 1) return "\xe2\x80\xa6";
    return text.substr(0, static_cast<size_t>(width - 1)) + "\xe2\x80\xa6";
}

inline void appendHaloSpaces(std::string& out, int cells, const char* bg) {
    if (cells <= 0) return;
    out += bg;
    out.append(static_cast<size_t>(cells), ' ');
    out += COLOR_RESET;
}

// Builds the centered hero row. Letters are spaced when the center column is
// wide enough, which approximates a larger font using terminal cells while
// keeping caret and state colours aligned. Halo padding is only applied when
// the setting is on and there is room, so narrow terminals stay intact.
inline std::string buildActiveColumn(const std::string& text,
                                     const WordToken& token,
                                     const std::vector<std::string>& typed,
                                     int centerWidth, bool halo) {
    const size_t cursor = typed.size();
    const size_t charCount = token.end - token.start;
    if (charCount == 0) return std::string(static_cast<size_t>(centerWidth), ' ');

    const int haloPad = halo ? HALO_SIDE_PAD : 0;
    const bool spaced =
        centerWidth >= static_cast<int>(2 * charCount + 1) + 2 * haloPad;
    const int wordWidth = spaced ? static_cast<int>(2 * charCount + 1)
                                 : static_cast<int>(charCount + 1);
    const int sidePad =
        halo ? std::min(HALO_SIDE_PAD, std::max(0, (centerWidth - wordWidth) / 2))
             : 0;
    const bool useHalo = halo && sidePad > 0;
    const int bandWidth = wordWidth + 2 * sidePad;
    const int leftPad = std::max(0, (centerWidth - bandWidth) / 2);
    const int rightPad = std::max(0, centerWidth - leftPad - bandWidth);

    std::string out;
    appendSpaces(out, leftPad);

    const int outerPad = sidePad > 1 ? sidePad - 1 : 0;
    if (useHalo) {
        appendHaloSpaces(out, outerPad, HALO_OUTER_BG);
        appendHaloSpaces(out, sidePad - outerPad, HALO_INNER_BG);
    }

    const auto appendCell = [&](const std::string& glyph, const char* fg) {
        if (useHalo) out += HALO_INNER_BG;
        out += fg;
        out += glyph;
        out += COLOR_RESET;
    };
    const auto appendGap = [&]() {
        if (useHalo) {
            appendHaloSpaces(out, 1, HALO_INNER_BG);
        } else {
            out += ' ';
        }
    };

    for (size_t i = 0; i < charCount; ++i) {
        const size_t globalIndex = token.start + i;
        const char expected = text[globalIndex];
        std::string glyph(1, expected);
        const char* fg = COLOR_ACTIVE_UNTYPED;
        if (globalIndex < cursor) {
            const bool ok =
                globalIndex < typed.size() && typed[globalIndex].size() == 1 &&
                typed[globalIndex][0] == expected;
            if (ok) {
                fg = COLOR_TEXT_BOLD;
            } else {
                fg = COLOR_ERROR_BOLD;
                if (globalIndex < typed.size()) glyph = typed[globalIndex];
            }
        } else if (globalIndex == cursor) {
            fg = COLOR_CURSOR;
        }
        appendCell(glyph, fg);
        if (spaced) appendGap();
    }

    // Trailing cursor cell lets the caret sit on the separator space after the
    // word without changing the hero width between letters and space presses.
    if (cursor >= token.end) {
        appendCell(" ", COLOR_CURSOR);
    } else {
        appendGap();
    }

    if (useHalo) {
        appendHaloSpaces(out, sidePad - outerPad, HALO_INNER_BG);
        appendHaloSpaces(out, outerPad, HALO_OUTER_BG);
    }
    appendSpaces(out, rightPad);
    return out;
}

inline std::vector<std::string> buildGhostRows(const std::string& nextText,
                                               int ghostWidth) {
    std::vector<std::string> rows(LANE_ROWS, "");
    if (nextText.empty()) return rows;
    const auto rightAlign = [&](const std::string& styled, int visible) {
        return std::string(static_cast<size_t>(std::max(0, ghostWidth - visible)),
                           ' ') +
               styled;
    };
    rows[1] = rightAlign(std::string(COLOR_DIM) + "NEXT " + COLOR_RESET +
                             COLOR_ACCENT + "\xe2\x86\x92" + COLOR_RESET,
                         6);
    const std::string fitted = fitPlain(nextText, ghostWidth);
    rows[2] = rightAlign(
        std::string(COLOR_GHOST) + fitted + COLOR_RESET,
        static_cast<int>(fitted.size()));
    return rows;
}

inline std::string buildTelemetryRow(const std::string& content,
                                     int visibleWidth, int telemetryWidth) {
    std::string out = std::string(COLOR_DIM) + "\xe2\x94\x82" + COLOR_RESET + " ";
    out += content;
    appendSpaces(out, telemetryWidth - 2 - visibleWidth);
    return out;
}

inline std::vector<std::string> buildTelemetryRows(
    const GameState& game, GameState::TimePoint now, int telemetryWidth) {
    std::vector<std::string> rows(
        LANE_ROWS, buildTelemetryRow("", 0, telemetryWidth));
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
    const double ratio =
        std::clamp(wpmValue / MAX_METER_WPM, 0.0, 1.0);
    const int filled = static_cast<int>(std::llround(ratio * barWidth));
    std::string meter;
    for (int i = 0; i < barWidth; ++i) {
        meter += (i < filled) ? COLOR_ACCENT : COLOR_DIM;
        meter += (i < filled) ? "\xe2\x96\x88" : "\xe2\x96\x91";
        meter += COLOR_RESET;
    }
    rows[2] = buildTelemetryRow(meter, barWidth, telemetryWidth);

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
        const int filled = static_cast<int>(
            std::llround(std::clamp(progress, 0.0, 1.0) * barWidth));
        for (int i = 0; i < barWidth; ++i) {
            content += (i < filled) ? COLOR_ACCENT : COLOR_DIM;
            content += (i < filled) ? "\xe2\x96\x88" : "\xe2\x96\x91";
            content += COLOR_RESET;
        }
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
                24, std::max(1, lane.laneWidth - static_cast<int>(label.size())));
            const int filled = static_cast<int>(
                std::llround((static_cast<double>(activeIndex) /
                              static_cast<double>(count)) *
                             barWidth));
            for (int i = 0; i < barWidth; ++i) {
                content += (i < filled) ? COLOR_ACCENT : COLOR_DIM;
                content += (i < filled) ? "\xe2\x96\x88" : "\xe2\x96\x91";
                content += COLOR_RESET;
            }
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

inline std::string buildConfigSummary(const GameState& game,
                                      const RenderOptions& options,
                                      int& visibleWidth) {
    std::string out;
    const auto addBadge = [&](const char* glyph, bool active) {
        out += active ? COLOR_ACCENT_BOLD : COLOR_DIM;
        out += glyph;
        out += COLOR_RESET;
        out += ' ';
    };
    addBadge("@", options.punctuation);
    addBadge("#", options.numbers);
    addBadge("\xe2\x97\x89", options.halo);
    const std::string label = modeLabel(game);
    out += std::string(COLOR_MID) + label + COLOR_RESET;
    visibleWidth = 6 + static_cast<int>(label.size());
    return out;
}

inline void appendHeader(std::string& out, const GameState& game,
                         const RenderOptions& options, int cols) {
    const int margin = horizontalPadding(cols);
    int summaryWidth = 0;
    const std::string summary =
        buildConfigSummary(game, options, summaryWidth);
    const int brandWidth = 7;
    const int summaryStart = cols - margin - summaryWidth;
    appendSpaces(out, margin);
    out += std::string(COLOR_ACCENT_BOLD) + "keyrush" + COLOR_RESET;
    if (summaryStart > margin + brandWidth) {
        appendSpaces(out, summaryStart - (margin + brandWidth));
        out += summary;
    }
    out += "\033[K\n";
}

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
    appendPart("`", "halo", false);
    appendPart("esc", "quit", false);
    visibleWidth = width;
    return out;
}

// Finished view is a compact centered card. Elapsed comes from the stored
// finish time so the numbers freeze while the player reads them.
inline void drawResults(std::string& out, const GameState& game,
                        const TerminalSize& size, GameState::TimePoint now) {
    struct ResultLine {
        std::string text;
        std::string_view style;
    };
    const int elapsedWhole =
        static_cast<int>(std::llround(game.elapsedSeconds(now)));
    const double accuracyValue = game.keys() == 0 ? 100.0 : game.accuracy();
    const std::vector<ResultLine> lines = {
        {"keyrush results", COLOR_ACCENT_BOLD},
        {"", {}},
        {"WPM        " + formatFixed(game.wpm(now)), COLOR_TEXT_BOLD},
        {"Accuracy   " + formatFixed(accuracyValue) + "%", COLOR_TEXT_BOLD},
        {"Time       " + std::to_string(elapsedWhole) + "s", COLOR_TEXT_BOLD},
        {"Correct    " + std::to_string(game.correctChars()) + " chars",
         COLOR_TEXT_BOLD},
        {"", {}},
        {"R / Tab  retry      Esc  quit", COLOR_DIM},
    };

    int cardWidth = 0;
    for (const ResultLine& line : lines) {
        cardWidth = std::max(cardWidth, static_cast<int>(line.text.size()));
    }
    const int leftPad = std::max(0, (size.cols - cardWidth) / 2);
    const int topPad =
        verticalTopPadding(size.rows, static_cast<int>(lines.size()));
    for (int i = 0; i < topPad; ++i) appendBlankLine(out);

    for (size_t i = 0; i < lines.size(); ++i) {
        const ResultLine& line = lines[i];
        if (line.text.empty()) {
            appendBlankLine(out);
            continue;
        }
        appendSpaces(out, leftPad);
        if (!line.style.empty()) out += line.style;
        out += line.text;
        if (!line.style.empty()) out += COLOR_RESET;
        out += "\033[K";
        const bool lastLine = i + 1 == lines.size();
        const bool lastRow =
            topPad + static_cast<int>(i) == size.rows - 1;
        if (!(lastLine && lastRow)) out += '\n';
    }
}

// Active Spotlight Lane view: brand strip, centered 3-column lane (ghost next
// word, hero active word, telemetry), progress pips/bar, and anchored hint.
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
        centerRows[2] = buildActiveColumn(
            game.text(), tokens[activeIndex], game.typed(), lane.centerWidth,
            options.halo);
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

// Single draw entry point chooses results vs active layout before emitting;
// callers only track whether state changed via their dirty flag.
inline void draw(const GameState& game, const TerminalSize& size,
                 GameState::TimePoint now, const RenderOptions& options = {}) {
    std::string out;
    beginFrame(out);
    if (game.finished()) {
        drawResults(out, game, size, now);
    } else {
        drawActive(out, game, size, now, options);
    }
    endFrame(out);
}

}
