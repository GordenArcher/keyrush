#pragma once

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

}
