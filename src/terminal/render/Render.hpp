#pragma once

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/Wrap.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// ANSI SGR codes kept as named constants so the layout code below stays
// readable instead of repeating escape sequences everywhere. The focus
// variants let completed lines recede while the active line stays bright.
constexpr const char* COLOR_RESET = "\033[0m";
constexpr const char* COLOR_DIM = "\033[90m";
constexpr const char* COLOR_CORRECT = "\033[32m";
constexpr const char* COLOR_DONE_CORRECT = "\033[2;32m";
constexpr const char* COLOR_WRONG = "\033[41m";
// Yellow accent mirrors the reference caret and timed progress fill. Underline
// plus bold keeps the caret visible on glyphs and on trailing space cells.
constexpr const char* COLOR_ACCENT = "\033[33m";
constexpr const char* COLOR_CURSOR = "\033[1;4;33m";
constexpr const char* COLOR_BOLD = "\033[1m";

// Fixed rows around the wrapped text block: mode label above, stats and
// optional timed progress bar below, plus the top wordmark and bottom hint.
// The viewport row budget is derived from these plus the gaps below, so changing
// emitted rows without updating these constants will clip content.
constexpr int TOP_BRAND_ROWS = 1;
constexpr int BOTTOM_HINT_ROWS = 1;
constexpr int MODE_LABEL_ROWS = 1;
constexpr int STATS_ROWS = 1;
constexpr int TIMED_PROGRESS_ROWS = 1;
constexpr int SECTION_GAP_ROWS = 1;
constexpr int LINE_SPACING_ROWS = 1;

// Horizontal margins keep the typing block from touching the terminal edges.
// The divider shrinks the margin on narrow terminals instead of eating the
// whole readable width, and one extra column stays unused for auto-wrap safety.
constexpr int HORIZONTAL_PADDING = 3;
constexpr int PADDING_SHRINK_DIVISOR = 6;
// Wide terminals get a centered reading column instead of one stretched line
// with header elements pushed to opposite sides. 54 cells makes 25 words fill
// three roomy lines, approximating larger type without changing terminal font.
constexpr int MAX_CONTENT_WIDTH = 54;
constexpr int MAX_PROGRESS_BAR = 36;
constexpr int MIN_PROGRESS_BAR = 8;
constexpr int PROGRESS_BAR_MARGIN = 4;

constexpr std::string_view BRAND = "keyrush";

// Small pure layout helpers. Keeping centering math separate from escape code
// emission makes the calculation testable without capturing terminal output.
inline int verticalTopPadding(int terminalRows, int contentRows) {
    if (contentRows <= 0 || terminalRows <= contentRows) return 0;
    return (terminalRows - contentRows) / 2;
}

inline int horizontalPadding(int terminalCols) {
    const int available = std::max(0, terminalCols - 1);
    return std::min(HORIZONTAL_PADDING, available / PADDING_SHRINK_DIVISOR);
}

struct ContentColumn {
    int left = 0;
    int width = 1;
};

// Resolves where the typing column starts and how wide it may get. The last
// terminal column is reserved for auto-wrap safety, then the column is capped
// at MAX_CONTENT_WIDTH and centered inside the remaining usable width. On
// narrow terminals the cap does not bind and margins just shrink gracefully.
inline ContentColumn contentColumn(int terminalCols) {
    const int usable = std::max(1, terminalCols - 1);
    const int margin = horizontalPadding(terminalCols);
    const int available = std::max(1, usable - 2 * margin);
    const int width = std::min(MAX_CONTENT_WIDTH, available);
    const int left = margin + (available - width) / 2;
    return ContentColumn{left, width};
}

// Clamps the bar width between readable minimum and aesthetic maximum while
// never letting it grow wider than the content area on tiny terminals.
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

// Clears a whole row and advances so leftover text from a previous frame
// cannot show through vertical padding or the blank line between wrapped lines.
inline void appendBlankLine(std::string& out) { out += "\033[K\n"; }

// Centering math can produce negative indent on very narrow terminals, so clamp
// before converting to a repeat count. Side-effect writer keeps call sites terse.
inline void indent(std::string& out, int count) {
    out.append(static_cast<size_t>(std::max(0, count)), ' ');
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
    // Singular avoids the "1 words" header looking like a bug on one-word runs.
    const int words = game.wordCount();
    return std::to_string(words) + (words == 1 ? " word" : " words");
}

// Plain stats text without escape codes so the caller can center it by byte
// length; every character here is ASCII, so size equals visible width.
inline std::string statsText(const GameState& game, GameState::TimePoint now) {
    std::string line = "WPM " + formatFixed(game.wpm(now)) +
                       "   ACC " + formatFixed(game.accuracy()) + "%   ";
    // Timed shows countdown so urgency is the primary number; word mode shows
    // elapsed time because it counts up until the text is finished.
    if (game.timed()) {
        line += "TIME " + formatFixed(game.remainingSeconds(now)) + "s";
    } else {
        line += "TIME " + formatFixed(game.elapsedSeconds(now)) + "s";
    }
    return line;
}

// Draws the progress bar at the requested width. Clamping happens in
// progressBarWidth before this runs, but guard >0 so a zero width cannot loop
// strangely if a caller passes an unvalidated value.
inline std::string progressBar(const GameState& game, GameState::TimePoint now,
                               int barWidth) {
    const int width = std::max(1, barWidth);
    // Word mode never calls this, but guard divide by zero in case a malformed
    // duration reaches rendering.
    const double progress =
        game.durationSeconds() > 0.0
            ? game.elapsedSeconds(now) / game.durationSeconds()
            : 0.0;
    // Clamp before scaling so elapsed past the deadline cannot overflow the bar.
    const int filled = static_cast<int>(
        std::round(std::clamp(progress, 0.0, 1.0) * width));
    std::string bar;
    for (int i = 0; i < width; ++i) {
        // Filled cells carry the yellow accent, remaining track stays quiet grey.
        bar += (i < filled) ? COLOR_ACCENT : COLOR_DIM;
        bar += (i < filled) ? "\xe2\x96\x88" : "\xe2\x96\x91";
        bar += COLOR_RESET;
    }
    return bar;
}

// Finished view is a compact card centered both horizontally and vertically
// on the alternate screen. Elapsed time comes from the stored finish time so
// these numbers freeze while the player reads them.
inline void drawResults(std::string& out, const GameState& game,
                        const TerminalSize& size, GameState::TimePoint now) {
    struct ResultsLine {
        std::string text;
        std::string_view style;
    };
    // Round to whole seconds for the results summary; one decimal here adds
    // noise next to the WPM line and the exact value lives in WPM itself.
    const int elapsedWhole = static_cast<int>(std::llround(game.elapsedSeconds(now)));
    const std::vector<ResultsLine> lines = {
        {"keyrush results", COLOR_BOLD},
        {"", {}},
        {"WPM        " + formatFixed(game.wpm(now)), {}},
        {"Accuracy   " + formatFixed(game.accuracy()) + "%", {}},
        {"Time       " + std::to_string(elapsedWhole) + "s", {}},
        {"Correct    " + std::to_string(game.correctChars()) + " chars", {}},
        {"", {}},
        {"R / Tab  retry      Esc  quit", COLOR_DIM},
    };

    int cardWidth = 0;
    for (const ResultsLine& line : lines) {
        cardWidth = std::max(cardWidth, static_cast<int>(line.text.size()));
    }
    const int leftPad = std::max(0, (size.cols - cardWidth) / 2);
    const int topPad =
        verticalTopPadding(size.rows, static_cast<int>(lines.size()));
    for (int i = 0; i < topPad; ++i) appendBlankLine(out);

    for (const ResultsLine& line : lines) {
        // Blank lines separate the title, stats, and hint groups without
        // carrying trailing spaces that would trip terminal auto-wrap.
        if (line.text.empty()) {
            appendBlankLine(out);
            continue;
        }
        indent(out, leftPad);
        if (!line.style.empty()) out += line.style;
        out += line.text;
        if (!line.style.empty()) out += COLOR_RESET;
        out += "\033[K\n";
    }
}

// Active view rebuilt per frame. Full redraw is cheap for a few hundred bytes
// of text and avoids tracking cursor positions across wrapped lines and resizes.
inline void drawActive(std::string& out, const GameState& game,
                       const TerminalSize& size, GameState::TimePoint now) {
    // Timed mode adds a progress bar row, so the viewport row budget must
    // subtract the matching header height.
    // A bounded centered column keeps the header, stats, and text visually
    // attached on ultrawide terminals while still filling small screens.
    const ContentColumn column = contentColumn(size.cols);
    const int leftPad = column.left;
    const int contentWidth = column.width;

    // Fixed rows outside the wrapped text block: mode label, stats, gaps, and
    // the timed progress bar. Available text rows are what remains on screen
    // after brand and bottom hint rows are reserved.
    const int timedRows = game.timed() ? TIMED_PROGRESS_ROWS : 0;
    const int fixedBlockRows =
        MODE_LABEL_ROWS + 2 * SECTION_GAP_ROWS + STATS_ROWS + timedRows;
    const int availableTextRows = std::max(
        1, size.rows - TOP_BRAND_ROWS - BOTTOM_HINT_ROWS - fixedBlockRows);
    // Each wrapped line after the first costs its own row plus one blank
    // spacing row; solving for line count keeps the viewport inside the screen.
    const int maxTextLines = std::max(
        1, (availableTextRows + LINE_SPACING_ROWS) / (LINE_SPACING_ROWS + 1));

    const std::vector<TextLine> lines = wrapText(game.text(), contentWidth);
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
    // A one-line viewport has no room for that context, so it tracks the cursor.
    const bool overflows = static_cast<int>(lines.size()) > maxTextLines;
    size_t startLine = 0;
    if (overflows) {
        if (maxTextLines > 1 && cursorLine > 0) {
            startLine = cursorLine - 1;
        } else {
            startLine = cursorLine;
        }
    }
    // Clamp to available lines so tiny terminals never print past the bottom.
    const size_t endLine =
        std::min(lines.size(), startLine + static_cast<size_t>(maxTextLines));

    const int visibleLines = static_cast<int>(endLine - startLine);
    const int textRows =
        visibleLines * (LINE_SPACING_ROWS + 1) - LINE_SPACING_ROWS;
    const int blockRows = fixedBlockRows + textRows;
    // Brand sits at top-left like a small wordmark, the hint anchors to the last
    // row, and the mode + text + stats block centers between them.
    const int centeredArea =
        std::max(1, size.rows - TOP_BRAND_ROWS - BOTTOM_HINT_ROWS);
    const int topPad = verticalTopPadding(centeredArea, blockRows);

    indent(out, horizontalPadding(size.cols));
    out += std::string(COLOR_ACCENT) + COLOR_BOLD + std::string(BRAND) +
           COLOR_RESET + "\033[K\n";
    for (int i = 0; i < topPad; ++i) appendBlankLine(out);

    // Mode label sits just above the text block like a small context label.
    const std::string label = modeLabel(game);
    const int labelPad =
        std::max(0, (contentWidth - static_cast<int>(label.size())) / 2);
    indent(out, leftPad + labelPad);
    out += std::string(COLOR_DIM) + label + COLOR_RESET + "\033[K\n";
    appendBlankLine(out);

    // Wrong glyphs render as the actual typed character on red so the player
    // sees what they hit, not only which target character they missed.
    const std::vector<std::string>& typed = game.typed();
    for (size_t lineIndex = startLine; lineIndex < endLine; ++lineIndex) {
        // Blank spacing rows between wrapped lines make the text block feel
        // roomier without changing the actual font or glyph size.
        if (lineIndex != startLine) appendBlankLine(out);
        indent(out, leftPad);
        const TextLine& line = lines[lineIndex];
        const bool completedLine = lineIndex < cursorLine;
        for (size_t i = line.start; i < line.end; ++i) {
            const char expected = game.text()[i];
            if (i < typed.size()) {
                const bool ok =
                    typed[i].size() == 1 && typed[i][0] == expected;
                if (ok) {
                    // Completed lines dim their correct glyphs so the active
                    // line stays the brightest thing on screen.
                    out += completedLine ? COLOR_DONE_CORRECT : COLOR_CORRECT;
                } else {
                    out += COLOR_WRONG;
                }
                out += ok ? std::string(1, expected) : typed[i];
                out += COLOR_RESET;
            } else if (i == cursorIndex) {
                // Yellow underline reads as a caret while keeping the next
                // target glyph visible, including when that cell is a space.
                out += COLOR_CURSOR;
                out += expected;
                out += COLOR_RESET;
            } else {
                // Untyped text stays one quiet grey like read-ahead prose; the
                // typed glyphs and yellow caret carry the visual focus instead.
                out += COLOR_DIM;
                out += expected;
                out += COLOR_RESET;
            }
        }
        out += "\033[K\n";
    }
    appendBlankLine(out);

    const std::string statsLine = statsText(game, now);
    const int statsPad =
        std::max(0, (contentWidth - static_cast<int>(statsLine.size())) / 2);
    indent(out, leftPad + statsPad);
    out += std::string(COLOR_DIM) + statsLine + COLOR_RESET + "\033[K\n";

    if (game.timed()) {
        const int barWidth = progressBarWidth(contentWidth);
        const int barPad = std::max(0, (contentWidth - barWidth) / 2);
        indent(out, leftPad + barPad);
        out += progressBar(game, now, barWidth) + "\033[K\n";
    }

    // Anchor a quiet key hint on the last row when content fits above it.
    // Never write a newline on the final terminal row or the alt screen scrolls.
    const int hintRow = size.rows - BOTTOM_HINT_ROWS;
    const int drawnRows = TOP_BRAND_ROWS + topPad + blockRows;
    for (int row = drawnRows; row < hintRow; ++row) appendBlankLine(out);
    if (drawnRows <= hintRow) {
        constexpr std::string_view HINT = "esc quit   backspace fix";
        const int hintPad =
            std::max(0, (contentWidth - static_cast<int>(HINT.size())) / 2);
        indent(out, leftPad + hintPad);
        out += std::string(COLOR_DIM) + std::string(HINT) + COLOR_RESET +
               "\033[K";
    }
}

// Single draw entry point chooses results vs active layout before emitting;
// callers only track whether state changed via their dirty flag.
inline void draw(const GameState& game, const TerminalSize& size,
                 GameState::TimePoint now) {
    std::string out;
    beginFrame(out);
    // Finished takes priority even if a resize arrives while results show.
    if (game.finished()) {
        drawResults(out, game, size, now);
    } else {
        drawActive(out, game, size, now);
    }
    endFrame(out);
}

}
