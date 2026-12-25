#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "game/words/TextOptions.hpp"

// Defaults match a bare `keyrush` run so callers only set fields they care
// about, especially for one-off word or timed configurations.
struct GameConfig {
    bool timed = false;
    int wordCount = 25;
    double durationSeconds = 0.0;
    TextOptions text;
    uint32_t seed = 0;
    // Empty means the compiled word bank; non-empty replaces it for --words.
    std::vector<std::string> customWords;
    // Code and custom text modes use sourceText verbatim instead of WordPicker
    // output. Code shows a filename in the header; custom shows "custom".
    bool code = false;
    bool custom = false;
    std::string sourceText;
    std::string codeName;
};
