#pragma once

namespace render {

// Presentation-only settings passed from main. Keeping them out of GameState
// means changing badges never touches text, timer, or score.
struct RenderOptions {
    bool punctuation = false;
    bool numbers = false;
};

}
