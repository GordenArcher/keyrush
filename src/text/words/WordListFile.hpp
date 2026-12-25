#pragma once

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "text/format/TextFormat.hpp"

struct WordListResult {
    bool ok = true;
    std::vector<std::string> words;
    std::string error;
};

namespace text_words {

constexpr size_t MAX_WORD_LIST_BYTES = 20000;

// Word-bank files are commonly one word per line, space separated, or pasted
// as a comma list; treating all four ASCII separators uniformly covers those
// formats. Continuation bytes of UTF-8 words are >= 0x80 so they never collide.
inline bool isSeparator(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == ',';
}

inline std::vector<std::string> splitWords(const std::string& raw) {
    std::vector<std::string> words;
    std::string current;
    for (const char ch : raw) {
        if (isSeparator(ch)) {
            if (!current.empty()) {
                words.push_back(std::move(current));
                current.clear();
            }
            continue;
        }
        current += ch;
    }
    if (!current.empty()) words.push_back(std::move(current));
    return words;
}

}  // namespace text_words

// Loads a custom word bank from disk. Validation shares the same text rules as
// code/custom modes so binary or malformed UTF-8 files fail loudly instead of
// producing broken hero glyphs.
inline WordListResult loadWordListFile(const std::string& path) {
    WordListResult result;
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        result.ok = false;
        result.error = "cannot open word list file: " + path;
        return result;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) {
        result.ok = false;
        result.error = "failed reading word list file: " + path;
        return result;
    }
    const std::string raw = buffer.str();
    if (!text_format::isValidText(raw)) {
        result.ok = false;
        result.error =
            "word list file must be text (binary or invalid UTF-8 byte found)";
        return result;
    }
    if (raw.size() > text_words::MAX_WORD_LIST_BYTES) {
        result.ok = false;
        result.error = "word list file is too large (max " +
                       std::to_string(text_words::MAX_WORD_LIST_BYTES) +
                       " bytes)";
        return result;
    }
    std::vector<std::string> words = text_words::splitWords(raw);
    if (words.empty()) {
        result.ok = false;
        result.error = "word list file has no words";
        return result;
    }
    result.words = std::move(words);
    return result;
}
