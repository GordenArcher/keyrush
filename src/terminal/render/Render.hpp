#pragma once

#include "game/state/GameState.hpp"
#include "terminal/render/frame/Frame.hpp"
#include "terminal/render/options/RenderOptions.hpp"
#include "terminal/render/views/ActiveView.hpp"
#include "terminal/render/views/ResultsView.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace render {

// Single draw entry point chooses results vs active layout before emitting;
// callers only track whether state changed via their dirty flag. Capability
// modules own the actual columns, chrome, and progress drawing.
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
