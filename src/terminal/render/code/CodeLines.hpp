#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace render {

// Line range [start, end) over the UTF-8 character vector, excluding the
// terminating newline. A line has a newline when end < chars.size() and
// chars[end] == "\n".
struct CodeLine {
    size_t start = 0;
    size_t end = 0;
};

// Splits normalized code characters into physical lines. Indexing characters
// rather than bytes keeps cursor positions aligned with GameState's typed
// entries when source files contain non-ASCII comments or symbols.
inline std::vector<CodeLine> splitCodeLines(
    const std::vector<std::string>& chars) {
    std::vector<CodeLine> lines;
    if (chars.empty()) return lines;
    size_t start = 0;
    while (start < chars.size()) {
        size_t end = start;
        while (end < chars.size() && chars[end] != "\n") ++end;
        lines.push_back(CodeLine{start, end});
        if (end == chars.size()) break;
        start = end + 1;
        // A normalized source has no trailing newline, but if a raw text ends
        // with one do not invent a phantom empty final line.
        if (start == chars.size()) break;
    }
    return lines;
}

// Cursor line uses the same last-start-before-cursor rule as the word lane:
// a cursor sitting on a newline still belongs to the line being finished, and
// only the keypress after it moves focus to the next line.
inline size_t findCursorLine(const std::vector<CodeLine>& lines,
                             size_t cursor) {
    if (lines.empty()) return 0;
    size_t active = 0;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].start <= cursor) active = i;
    }
    return active;
}

// Gutter width depends on the largest line number so line numbers right-align
// without a fixed width wasting horizontal space in short files.
inline int digitsForLineCount(size_t lineCount) {
    int digits = 1;
    size_t value = std::max<size_t>(1, lineCount);
    while (value >= 10) {
        ++digits;
        value /= 10;
    }
    return digits;
}

}
