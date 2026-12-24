#pragma once

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/Wrap.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// ANSI SGR codes kept as named constants so the layout code below stays
// readable instead of repeating escape sequences everywhere.
constexpr const char* COLOR_RESET = "\033[0m";
constexpr const char* COLOR_DIM = "\033[90m";
constexpr const char* COLOR_CORRECT = "\033[32m";
constexpr const char* COLOR_WRONG = "\033[41m";
constexpr const char* COLOR_CURSOR = "\033[1;4m";
constexpr const char* COLOR_BOLD = "\033[1m";

// Must match the lines drawActive emits above and below the text: the
// viewport row budget is derived from these, so layout changes that are not
// mirrored there will clip the hint or push text off screen.
constexpr int WORDS_HEADER_ROWS = 3;
constexpr int TIMED_HEADER_ROWS = 4;
constexpr int FOOTER_ROWS = 2;
constexpr int MAX_PROGRESS_BAR = 36;
constexpr int MIN_PROGRESS_BAR = 8;
constexpr int PROGRESS_BAR_MARGIN = 4;

// Move home and clear each line instead of a full clear so the 10Hz timed
// countdown redraw does not blink the whole screen.
inline void beginFrame(std::string& out) { out += "\033[H"; }

// Emits the buffered frame in one write and clears below the last line so
// leftover glyphs from a longer previous frame disappear without a full clear.
inline void endFrame(std::string& out) {
    out += "\033[J";
    std::cout << out << std::flush;
}

// Fixed precision keeps HUD columns from shifting as numbers change width.
// ostringstream avoids printf buffer sizing and composes cleanly with string
// concatenation in the HUD builders.
inline std::string formatFixed(double value, int precision = 1) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

// Mode label tells the player whether the time readout counts down or up
// before they start typing.
inline std::string modeLabel(const GameState& game) {
    if (game.timed()) {
        // Duration is parsed as whole seconds; zero precision renders 20.0 as
        // 20s so the header matches the CLI spelling.
        return formatFixed(game.durationSeconds(), 0) + "s timed";
    }
    return std::to_string(game.wordCount()) + " words";
}

// Bar width adapts to terminal width but stays clamped so tiny terminals still
// show visible progress and wide terminals do not get a full-screen stripe.
inline std::string progressBar(const GameState& game, GameState::TimePoint now,
                               int terminalCols) {
    const int barWidth = std::clamp(terminalCols - PROGRESS_BAR_MARGIN,
                                    MIN_PROGRESS_BAR, MAX_PROGRESS_BAR);
    // Word mode never calls this, but guard divide by zero in case a malformed
    // duration reaches rendering.
    const double progress =
        game.durationSeconds() > 0.0
            ? game.elapsedSeconds(now) / game.durationSeconds()
            : 0.0;
    // Clamp before scaling so elapsed past the deadline cannot overflow the bar.
    const int filled = static_cast<int>(
        std::round(std::clamp(progress, 0.0, 1.0) * barWidth));
    std::string bar;
    for (int i = 0; i < barWidth; ++i) {
        bar += (i < filled) ? "\xe2\x96\x88" : "\xe2\x96\x91";
    }
    return bar;
}

// WPM, accuracy, and time share one line so the text viewport stays anchored
// at the same row when numbers change. Timed mode shows remaining time.
inline void appendStatsLine(std::string& out, const GameState& game,
                            GameState::TimePoint now) {
    out += "WPM " + formatFixed(game.wpm(now)) +
           "   ACC " + formatFixed(game.accuracy()) + "%   ";
    // Timed shows countdown so urgency is the primary number; word mode shows
    // elapsed time because it counts up until the text is finished.
    if (game.timed()) {
        out += "TIME " + formatFixed(game.remainingSeconds(now)) + "s";
    } else {
        out += "TIME " + formatFixed(game.elapsedSeconds(now)) + "s";
    }
    out += "\033[K\n";
}

// Finished view fills the same alternate screen until retry or quit. Elapsed
// time comes from the stored finish time so these numbers freeze.
inline void drawResults(std::string& out, const GameState& game,
                        GameState::TimePoint now) {
    // Round to whole seconds for the results summary; one decimal here adds
    // noise next to the WPM line and the exact value lives in WPM itself.
    const int elapsedWhole = static_cast<int>(std::llround(game.elapsedSeconds(now)));
    out += std::string(COLOR_BOLD) + "keyrush results" + COLOR_RESET + "\033[K\n\n";
    out += "  WPM        " + formatFixed(game.wpm(now)) + "\033[K\n";
    out += "  Accuracy   " + formatFixed(game.accuracy()) + "%\033[K\n";
    out += "  Time       " + std::to_string(elapsedWhole) + "s\033[K\n";
    out += "  Correct    " + std::to_string(game.correctChars()) +
           " chars\033[K\n\n";
    out += std::string(COLOR_DIM) + "  R / Tab  retry      Esc  quit" +
           COLOR_RESET + "\033[K\n";
}

// Active view rebuilt per frame. Full redraw is cheap for a few hundred bytes
// of text and avoids tracking cursor positions across wrapped lines and resizes.
inline void drawActive(std::string& out, const GameState& game,
                       const TerminalSize& size, GameState::TimePoint now) {
    // Timed mode adds a progress bar row, so the viewport row budget must
    // subtract the matching header height.
    const int headerRows = game.timed() ? TIMED_HEADER_ROWS : WORDS_HEADER_ROWS;

    out += std::string(COLOR_BOLD) + "keyrush" + COLOR_RESET +
           std::string(COLOR_DIM) + "   " + modeLabel(game) + COLOR_RESET +
           "\033[K\n";
    appendStatsLine(out, game, now);
    if (game.timed()) {
        out += std::string(COLOR_CORRECT) + progressBar(game, now, size.cols) +
               COLOR_RESET + "\033[K\n";
    }
    out += "\033[K\n";

    // Leave the last column untouched because writing into it triggers the
    // terminal's auto-wrap and doubles every visual line break.
    const int contentWidth = std::max(1, size.cols - 1);
    const std::vector<TextLine> lines = wrapText(game.text(), contentWidth);
    const int maxTextRows = std::max(1, size.rows - headerRows - FOOTER_ROWS);
    // Cursor is the next untyped index. Find its wrapped line so the viewport
    // can scroll while keeping the active line visible.
    const size_t cursorIndex = game.typed().size();

    size_t cursorLine = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (cursorIndex >= lines[i].start && cursorIndex < lines[i].end) {
            cursorLine = i;
            break;
        }
        // Fallback to the last passed line handles a cursor sitting at the end
        // of a non-finished text; finished runs render the results screen.
        if (cursorIndex >= lines[i].end) cursorLine = i;
    }
    // Once the text outgrows the screen, keep one finished line above the
    // cursor so the player has a little context while the viewport scrolls.
    const bool overflows = static_cast<int>(lines.size()) > maxTextRows;
    size_t startLine = 0;
    if (overflows && cursorLine > 0) startLine = cursorLine - 1;
    // Clamp to available lines so tiny terminals never print past the bottom.
    const size_t endLine =
        std::min(lines.size(), startLine + static_cast<size_t>(maxTextRows));

    // Wrong glyphs render as the actual typed character on red so the player
    // sees what they hit, not only which target character they missed.
    const std::vector<std::string>& typed = game.typed();
    for (size_t lineIndex = startLine; lineIndex < endLine; ++lineIndex) {
        const TextLine& line = lines[lineIndex];
        for (size_t i = line.start; i < line.end; ++i) {
            const char expected = game.text()[i];
            if (i < typed.size()) {
                const bool ok =
                    typed[i].size() == 1 && typed[i][0] == expected;
                out += ok ? COLOR_CORRECT : COLOR_WRONG;
                out += ok ? std::string(1, expected) : typed[i];
                out += COLOR_RESET;
            } else if (i == cursorIndex) {
                // Highlight the next target cell so the player can see where
                // the next keypress will land, including on a trailing space.
                out += COLOR_CURSOR;
                out += expected;
                out += COLOR_RESET;
            } else {
                out += COLOR_DIM;
                out += expected;
                out += COLOR_RESET;
            }
        }
        out += "\033[K\n";
    }
    out += "\033[K\n";
    out += std::string(COLOR_DIM) +
           "Esc quit   Backspace fix   type highlighted text" + COLOR_RESET +
           "\033[K\n";
}

// Single draw entry point chooses results vs active layout before emitting;
// callers only track whether state changed via their dirty flag.
inline void draw(const GameState& game, const TerminalSize& size,
                 GameState::TimePoint now) {
    std::string out;
    beginFrame(out);
    // Finished takes priority even if a resize arrives while results show.
    if (game.finished()) {
        drawResults(out, game, now);
    } else {
        drawActive(out, game, size, now);
    }
    endFrame(out);
}

}
