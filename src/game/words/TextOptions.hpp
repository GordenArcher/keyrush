#pragma once

// Toggles for harder text generation. Kept separate from GameConfig so the
// picker and CLI can share the flags without pulling in game state.
struct TextOptions {
    bool punctuation = false;
    bool numbers = false;
};
