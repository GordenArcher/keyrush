#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

#include "game/state/GameState.hpp"
#include "terminal/render/format/Format.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/paint/Palette.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// Finished view is a compact centered card. Elapsed comes from the stored
// finish time so the numbers freeze while the player reads them. The final row
// check avoids emitting a newline on the bottom terminal row, which would
// scroll the alternate screen and shift the card.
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

}
