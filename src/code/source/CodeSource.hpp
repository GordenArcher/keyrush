#pragma once

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "input/utf8/Utf8.hpp"

// Result envelope for file loading so main can print a clear error and exit
// without exceptions or partial state.
struct CodeLoadResult {
    bool ok = true;
    std::string text;
    std::string error;
};

namespace code_source {

constexpr int TAB_WIDTH = 4;
constexpr size_t MAX_SOURCE_CHARS = 4000;

// Source allows printable ASCII, tab/newline/CR, and well-formed UTF-8
// sequences. Control bytes, NULs, and broken continuation bytes are rejected
// as binary so the game never asks the player to type unrenderable bytes.
inline bool isValidSourceText(const std::string& raw) {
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
// outer blank lines, and removes trailing newlines so finishing the file does
// not require an invisible final Enter. Internal blank lines are preserved
// because real source files use them for rhythm. Continuation bytes of a
// multi-byte sequence do not advance the tab-stop column count.
inline std::string normalizeSource(const std::string& raw) {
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

}  // namespace code_source

// Reads a source file, validates it as text, then normalizes it into the exact
// character stream the typing test will require. Bounds are checked after
// normalization so trailing whitespace does not trip the limit.
inline CodeLoadResult loadCodeSource(const std::string& path) {
    CodeLoadResult result;
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        result.ok = false;
        result.error = "cannot open source file: " + path;
        return result;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) {
        result.ok = false;
        result.error = "failed reading source file: " + path;
        return result;
    }
    const std::string raw = buffer.str();
    if (!code_source::isValidSourceText(raw)) {
        result.ok = false;
        result.error =
            "source file must be text (binary or invalid UTF-8 byte found)";
        return result;
    }

    std::string normalized = code_source::normalizeSource(raw);
    if (normalized.empty()) {
        result.ok = false;
        result.error = "source file has no typable text";
        return result;
    }
    if (normalized.size() > code_source::MAX_SOURCE_CHARS) {
        result.ok = false;
        result.error = "source file is too large (max " +
                       std::to_string(code_source::MAX_SOURCE_CHARS) +
                       " characters after formatting)";
        return result;
    }
    result.text = std::move(normalized);
    return result;
}
