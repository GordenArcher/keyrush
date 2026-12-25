#pragma once

#include <string>
#include <vector>

#include "text/format/TextFormat.hpp"

namespace custom_text {

// Word-mode typing wants clean single-space word separators while still
// allowing poems and paragraphs to keep their line breaks. Tabs and space runs
// collapse to one space, each line is trimmed, and lines join with '\n' again;
// blank lines survive so stanza breaks can still be typed with repeated Enter.
inline std::string normalizeCustomText(const std::string& raw) {
    std::vector<std::string> lines;
    std::string current;
    bool pendingSpace = false;

    const auto finishLine = [&]() {
        while (!current.empty() && current.back() == ' ') current.pop_back();
        lines.push_back(current);
        current.clear();
        pendingSpace = false;
    };

    for (size_t i = 0; i < raw.size(); ++i) {
        const char ch = raw[i];
        if (ch == '\r') {
            if (i + 1 < raw.size() && raw[i + 1] == '\n') continue;
            finishLine();
            continue;
        }
        if (ch == '\n') {
            finishLine();
            continue;
        }
        if (ch == ' ' || ch == '\t') {
            // Leading whitespace is dropped; internal runs become one pending
            // separator applied only when another visible glyph follows.
            if (!current.empty()) pendingSpace = true;
            continue;
        }
        if (pendingSpace) {
            current += ' ';
            pendingSpace = false;
        }
        current += ch;
    }
    if (!current.empty() || lines.empty()) finishLine();

    size_t first = 0;
    while (first < lines.size() && lines[first].empty()) ++first;
    size_t last = lines.size();
    while (last > first && lines[last - 1].empty()) --last;

    std::string out;
    for (size_t i = first; i < last; ++i) {
        if (i > first) out += '\n';
        out += lines[i];
    }
    return out;
}

}  // namespace custom_text

// Validates UTF-8, normalizes spacing/line breaks, then applies the shared
// empty/size guards. The UI still types exact punctuation, capitals, and
// paragraph breaks from the normalized result.
inline TextResult prepareCustomText(const std::string& raw) {
    TextResult result;
    if (!text_format::isValidText(raw)) {
        result.ok = false;
        result.error = "custom text must be text (binary or invalid UTF-8 byte found)";
        return result;
    }
    std::string normalized = custom_text::normalizeCustomText(raw);
    if (normalized.empty()) {
        result.ok = false;
        result.error = "custom text has no typable text";
        return result;
    }
    if (normalized.size() > text_format::MAX_TEXT_BYTES) {
        result.ok = false;
        result.error = "custom text is too large (max " +
                       std::to_string(text_format::MAX_TEXT_BYTES) +
                       " bytes after formatting)";
        return result;
    }
    result.text = std::move(normalized);
    return result;
}
