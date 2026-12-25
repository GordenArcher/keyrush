#pragma once

#include <cstdint>
#include <string>

#include "game/words/TextOptions.hpp"

// Defaults match a bare `keyrush` run so callers only set fields they care
// about, especially for one-off word or timed configurations.
struct GameConfig {
    bool timed = false;
    int wordCount = 25;
    double durationSeconds = 0.0;
    TextOptions text;
    uint32_t seed = 0;
    // Code mode uses sourceText verbatim instead of WordPicker output. The
    // name is shown in the header so the player knows what file is loaded.
    bool code = false;
    std::string sourceText;
    std::string codeName;
};
