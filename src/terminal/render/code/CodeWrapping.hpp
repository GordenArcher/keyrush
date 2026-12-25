#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "terminal/render/code/CodeLines.hpp"

namespace render {

constexpr size_t NO_NEWLINE = static_cast<size_t>(-1);

// Visual row range within one physical line. Wrapped continuation rows omit
// the gutter line number. Only the final row of a line may carry newlineIndex
// so the Enter marker appears once at the real end of the code line.
struct CodeRow {
    size_t lineIndex = 0;
    size_t start = 0;
    size_t end = 0;
    size_t newlineIndex = NO_NEWLINE;
    bool continuation = false;
};

// Wraps physical code lines by character count to fit the pane. A line that
// ends with a newline reserves one cell for the Enter marker so the marker
// never wraps onto a row of its own; long code lines wrap at fixed width.
inline std::vector<CodeRow> buildCodeRows(
    const std::vector<std::string>& chars,
    const std::vector<CodeLine>& lines, int contentWidth) {
    std::vector<CodeRow> rows;
    for (size_t lineIndex = 0; lineIndex < lines.size(); ++lineIndex) {
        const CodeLine& line = lines[lineIndex];
        const bool hasNewline =
            line.end < chars.size() && chars[line.end] == "\n";
        const int cap = std::max(1, contentWidth - (hasNewline ? 1 : 0));

        if (line.start == line.end) {
            rows.push_back(CodeRow{lineIndex, line.start, line.end,
                                   hasNewline ? line.end : NO_NEWLINE, false});
            continue;
        }

        size_t position = line.start;
        bool firstRow = true;
        while (position < line.end) {
            const size_t next = std::min(
                line.end, position + static_cast<size_t>(cap));
            const bool lastRow = next == line.end;
            rows.push_back(CodeRow{
                lineIndex, position, next,
                (lastRow && hasNewline) ? line.end : NO_NEWLINE, !firstRow});
            position = next;
            firstRow = false;
        }
    }
    return rows;
}

// Active visual row is the last one whose start is at or before the cursor.
// At a wrap boundary the cursor equals the next row's start, so the next row
// becomes active; at a line's newline marker the next line starts later, so
// the final row of the current line stays active until Enter is pressed.
inline size_t findActiveCodeRow(const std::vector<CodeRow>& rows,
                                size_t cursor) {
    if (rows.empty()) return 0;
    size_t active = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].start <= cursor) active = i;
    }
    return active;
}

}
