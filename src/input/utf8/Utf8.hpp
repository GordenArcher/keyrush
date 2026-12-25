#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace utf8 {

// Returns how many bytes the sequence starting with lead should occupy, or 0
// for an invalid lead byte. Reading input byte-by-byte without this split a
// single multi-byte character into several fake keypresses.
inline int sequenceLength(unsigned char lead) {
    // The high bits encode the length, so mask off the payload bits before
    // comparing. Continuation bytes start with 10 and must not be accepted
    // as leads or a malformed stream would swallow the next character.
    if (lead < 0x80) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 0;
}

// Continuation bytes always have the top two bits set to 10. KeyReader uses
// this to reject malformed UTF-8 instead of folding a stray ASCII byte into
// a character and losing the next real keypress.
inline bool isContinuation(unsigned char byte) {
    // Masking the top two bits rejects lead and ASCII bytes in the same check.
    return (byte & 0xC0) == 0x80;
}

// Splits a UTF-8 string into one string per codepoint in source order. Code
// mode indexes typing by character rather than byte so multi-byte glyphs count
// as one keypress and render as one cell. Malformed lead bytes advance one
// byte to guarantee progress; file loading validates text before it gets here.
inline std::vector<std::string> splitChars(const std::string& text) {
    std::vector<std::string> chars;
    size_t i = 0;
    while (i < text.size()) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        int length = sequenceLength(lead);
        if (length < 1) length = 1;
        if (i + static_cast<size_t>(length) > text.size()) {
            length = static_cast<int>(text.size() - i);
        }
        bool valid = true;
        for (int j = 1; j < length; ++j) {
            if (!isContinuation(static_cast<unsigned char>(text[i + static_cast<size_t>(j)]))) {
                valid = false;
                break;
            }
        }
        if (length > 1 && !valid) {
            chars.push_back(text.substr(i, 1));
            ++i;
            continue;
        }
        chars.push_back(text.substr(i, static_cast<size_t>(length)));
        i += static_cast<size_t>(length);
    }
    return chars;
}

}
