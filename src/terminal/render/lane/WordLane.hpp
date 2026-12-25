#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Token range as [start, end) over the UTF-8 character vector. Whitespace
// separators occupy character indices between tokens, matching typed cursor
// positions so active/next word indexing works for generated text and custom
// multi-line prose/poems alike.
struct WordToken {
    size_t start = 0;
    size_t end = 0;
};

inline bool isWordSeparator(const std::string& ch) {
    return ch == " " || ch == "\n";
}

// Skips runs of spaces/newlines so blank lines and repeated Enter keys stay
// cursor positions between tokens instead of turning into empty words.
inline std::vector<WordToken> splitWordTokens(
    const std::vector<std::string>& chars) {
    std::vector<WordToken> tokens;
    size_t i = 0;
    while (i < chars.size()) {
        while (i < chars.size() && isWordSeparator(chars[i])) ++i;
        if (i >= chars.size()) break;
        const size_t start = i;
        while (i < chars.size() && !isWordSeparator(chars[i])) ++i;
        tokens.push_back(WordToken{start, i});
    }
    return tokens;
}

// Active token is the last one whose start is at or before the cursor. The
// separator after a word therefore stays attached to that word until the
// matching space/newline keypress moves the cursor to the next token.
inline size_t findActiveWordIndex(const std::vector<WordToken>& tokens,
                                  size_t cursor) {
    if (tokens.empty()) return 0;
    size_t active = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].start <= cursor) active = i;
    }
    return active;
}

inline std::string tokenText(const std::vector<std::string>& chars,
                             const WordToken& token) {
    std::string out;
    for (size_t i = token.start; i < token.end; ++i) out += chars[i];
    return out;
}
