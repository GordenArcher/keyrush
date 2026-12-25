#pragma once

#include <string>

#include "input/utf8/Utf8.hpp"

// Result envelope for text loading/formatting so callers can print a clear
// error and exit without exceptions or partial state.
struct TextResult {
    bool ok = true;
    std::string text;
    std::string error;
};

namespace text_format {

constexpr int TAB_WIDTH = 4;
constexpr size_t MAX_TEXT_BYTES = 4000;

// Allows printable ASCII, tab/newline/CR, and well-formed UTF-8 sequences.
// Control bytes, NULs, and broken continuation bytes are rejected as binary
// so the game never asks the player to type unrenderable bytes.
inline bool isValidText(const std::string& raw) {
    size_t i = 0;
    while (i < raw.size()) {
        const unsigned char byte = static_cast<unsigned char>(raw[i]);
        if (byte == '\n' || byte == '\t' || byte == '\r' ||
            (byte >= 0x20 && byte <= 0x7e)) {
            ++i;
            continue;
        }
        if (byte < 0x80) return false;
        const int length = utf8::sequenceLength(byte);
        if (length < 2 || i + static_cast<size_t>(length) > raw.size()) {
            return false;
        }
        for (int j = 1; j < length; ++j) {
            if (!utf8::isContinuation(
                    static_cast<unsigned char>(raw[i + static_cast<size_t>(j)]))) {
                return false;
            }
        }
        i += static_cast<size_t>(length);
    }
    return true;
}

// Expands tabs using tab stops, strips per-line trailing whitespace, trims
// outer blank lines, and removes trailing newlines so finishing a file does
// not require an invisible final Enter. Internal blank lines are preserved
// because real source files use them for rhythm. Continuation bytes of a
// multi-byte sequence do not advance the tab-stop column count.
inline std::string normalizeText(const std::string& raw) {
    std::vector<std::string> lines;
    std::string current;
    int column = 0;
    const auto finishLine = [&]() {
        while (!current.empty() && current.back() == ' ') current.pop_back();
        lines.push_back(current);
        current.clear();
        column = 0;
    };

    for (size_t i = 0; i < raw.size(); ++i) {
        const char ch = raw[i];
        if (ch == '\r') {
            // Drop CR in CRLF; a lone CR also acts as a line break for old
            // Mac-style files.
            if (i + 1 < raw.size() && raw[i + 1] == '\n') continue;
            finishLine();
            continue;
        }
        if (ch == '\n') {
            finishLine();
            continue;
        }
        if (ch == '\t') {
            // Advance to the next tab stop rather than always appending four
            // spaces, matching how editors display aligned code.
            const int spaces = TAB_WIDTH - (column % TAB_WIDTH);
            current.append(static_cast<size_t>(spaces), ' ');
            column += spaces;
            continue;
        }
        const unsigned char byte = static_cast<unsigned char>(ch);
        if (utf8::isContinuation(byte)) {
            current += ch;
            continue;
        }
        current += ch;
        column += 1;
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

// Shared validate -> normalize -> bounds step. label is used in error text so
// callers can distinguish "source file" from "custom text" without duplicating
// the same checks.
inline TextResult prepareText(const std::string& raw, const std::string& label) {
    TextResult result;
    if (!isValidText(raw)) {
        result.ok = false;
        result.error = label + " must be text (binary or invalid UTF-8 byte found)";
        return result;
    }
    std::string normalized = normalizeText(raw);
    if (normalized.empty()) {
        result.ok = false;
        result.error = label + " has no typable text";
        return result;
    }
    if (normalized.size() > MAX_TEXT_BYTES) {
        result.ok = false;
        result.error = label + " is too large (max " +
                       std::to_string(MAX_TEXT_BYTES) +
                       " bytes after formatting)";
        return result;
    }
    result.text = std::move(normalized);
    return result;
}

}  // namespace text_format
