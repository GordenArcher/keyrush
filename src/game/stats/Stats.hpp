#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace stats {

// Standard WPM definition (5 chars per word) so scores compare with typing
// sites. Guarding elapsed <= 0 avoids an infinite result when the test is
// finished or aborted before any measurable time has passed.
inline double computeWpm(int correctChars, double elapsedSeconds) {
    // Anything at or below zero would divide by zero, so report no score
    // instead of letting infinity leak into the HUD.
    if (elapsedSeconds <= 0.0) return 0.0;
    constexpr double CHARS_PER_WORD = 5.0;
    constexpr double SECONDS_PER_MINUTE = 60.0;
    const double minutes = elapsedSeconds / SECONDS_PER_MINUTE;
    return (correctChars / CHARS_PER_WORD) / minutes;
}

// Accuracy is based on keypresses, not the final text, so fixing a typo
// still costs accuracy. With zero keys there is no accuracy to report, so we
// return 0 instead of a misleading 100%.
inline double computeAccuracy(int keys, int mistakes) {
    // Zero keys means nothing was typed yet, so avoid dividing by zero and
    // do not claim a perfect score the player did not earn.
    if (keys <= 0) return 0.0;
    constexpr double PERCENT = 100.0;
    return PERCENT * (keys - mistakes) / keys;
}

// Text is ASCII while typed entries are full UTF-8 characters, so compare by
// index with an explicit single-byte check for the expected side.
inline int countCorrect(const std::string& text,
                        const std::vector<std::string>& typed) {
    // Timed runs can finish with only a prefix typed, so compare the overlap
    // instead of assuming both sides are the same length.
    const size_t limit = std::min(text.size(), typed.size());
    int correct = 0;
    for (size_t i = 0; i < limit; ++i) {
        if (typed[i].size() == 1 && typed[i][0] == text[i]) ++correct;
    }
    return correct;
}

}
