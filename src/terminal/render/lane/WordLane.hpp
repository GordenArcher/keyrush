#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Token range as [start, end) into the joined game text. Spaces occupy one
// index between tokens, matching the browser lane model so active/next word
// indexing behaves the same in both UIs.
struct WordToken {
    size_t start = 0;
    size_t end = 0;
};

// Splits generated text by single spaces. Generated text never has leading or
// trailing spaces, so a simple scan avoids allocating token strings here.
inline std::vector<WordToken> splitWordTokens(const std::string& text) {
    std::vector<WordToken> tokens;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find(' ', start);
        if (end == std::string::npos) end = text.size();
        tokens.push_back(WordToken{start, end});
        if (end == text.size()) break;
        start = end + 1;
    }
    return tokens;
}

// Active token is the last one whose start is at or before the cursor. The
// space after a word therefore stays attached to that word until the space
// keypress moves the cursor to the next token.
inline size_t findActiveWordIndex(const std::vector<WordToken>& tokens,
                                  size_t cursor) {
    if (tokens.empty()) return 0;
    size_t active = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i].start <= cursor) active = i;
    }
    return active;
}

inline std::string tokenText(const std::string& text, const WordToken& token) {
    return text.substr(token.start, token.end - token.start);
}
