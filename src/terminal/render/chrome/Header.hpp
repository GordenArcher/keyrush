#pragma once

#include <string>

#include "game/state/GameState.hpp"
#include "terminal/render/format/Format.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/layout/LaneLayout.hpp"
#include "terminal/render/options/RenderOptions.hpp"
#include "terminal/render/paint/Palette.hpp"

namespace render {

// Long file names would push the header past the terminal edge; keep enough
// of the basename to identify the file without crowding the brand.
constexpr size_t MAX_CODE_LABEL = 24;

// Mode label tells the player whether the time readout counts down or up
// before they start typing, or which source file is loaded in code mode.
inline std::string modeLabel(const GameState& game) {
    if (game.code()) {
        const std::string& name = game.codeName();
        const std::string base = name.empty() ? "code" : name;
        if (base.size() <= MAX_CODE_LABEL) return base;
        return base.substr(0, MAX_CODE_LABEL - 3) + "...";
    }
    if (game.custom()) return "custom";
    if (game.timed()) {
        return formatFixed(game.durationSeconds(), 0) + "s timed";
    }
    const int words = game.wordCount();
    return std::to_string(words) + (words == 1 ? " word" : " words");
}

// Builds the compact status badges for the top strip. Inactive options stay
// dim symbols instead of full labels so the header never competes with the
// hero word; active ones light up amber. Code mode hides badges because the
// punctuation/number options do not apply to source text.
inline std::string buildConfigSummary(const GameState& game,
                                      const RenderOptions& options,
                                      int& visibleWidth) {
    const std::string label = modeLabel(game);
    if (game.code() || game.custom()) {
        visibleWidth = static_cast<int>(label.size());
        return std::string(COLOR_MID) + label + COLOR_RESET;
    }
    std::string out;
    const auto addBadge = [&](const char* glyph, bool active) {
        out += active ? COLOR_ACCENT_BOLD : COLOR_DIM;
        out += glyph;
        out += COLOR_RESET;
        out += ' ';
    };
    addBadge("@", options.punctuation);
    addBadge("#", options.numbers);
    out += std::string(COLOR_MID) + label + COLOR_RESET;
    visibleWidth = 4 + static_cast<int>(label.size());
    return out;
}

// Brand sits at the left margin and badges right-align to the opposite margin.
// On very narrow terminals the badges are dropped rather than overflowing.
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

}
