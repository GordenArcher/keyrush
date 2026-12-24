#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

// Half-open range [start, end) into the source text. Render indexes text by
// these positions so typed glyphs stay aligned with wrapped visual lines.
struct TextLine {
    size_t start = 0;
    size_t end = 0;
};

// Breaks text at spaces so words are never split. The space at a break stays
// at the end of the previous line because the player still has to type it;
// dropping it would leave the cursor with nowhere to sit on that space.
inline std::vector<TextLine> wrapText(const std::string& text, int width) {
    std::vector<TextLine> lines;
    // Empty text has no lines; returning early avoids trying to find a word
    // boundary in an empty string.
    if (text.empty()) return lines;

    const size_t maxWidth = static_cast<size_t>(std::max(1, width));
    size_t lineStart = 0;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t wordEnd = text.find(' ', pos);
        if (wordEnd == std::string::npos) wordEnd = text.size();

        const bool firstOnLine = (pos == lineStart);
        // Reserve one cell for the trailing space when another word follows,
        // otherwise a line ending in a space could exceed the width limit.
        const bool hasMore = (wordEnd < text.size());
        const size_t needed = (wordEnd - lineStart) + (hasMore ? 1 : 0);
        // A word that does not fit moves to a new line, unless it is already
        // first on the line. Always accepting a first word prevents a word
        // wider than the terminal from looping forever on a narrow screen.
        if (!firstOnLine && needed > maxWidth) {
            // Break before the word so the separator space stays at the end
            // of the previous line. Re-evaluate this same word as the next
            // line's first word instead of duplicating the fits check below.
            lines.push_back(TextLine{lineStart, pos});
            lineStart = pos;
            continue;
        }
        if (!hasMore) {
            lines.push_back(TextLine{lineStart, wordEnd});
            break;
        }
        // Step past the separator; the next iteration decides whether it ends
        // up on this line or becomes the trailing cell of a break.
        pos = wordEnd + 1;
    }
    return lines;
}
