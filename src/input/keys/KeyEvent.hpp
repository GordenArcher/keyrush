#pragma once

#include <string>

// Ignore covers escape sequences and control bytes that must not count as
// keypresses, so the reader can distinguish "nothing happened" from "drop it".
enum class KeyKind {
    Char,
    Backspace,
    Escape,
    CtrlC,
    Tab,
    Enter,
    Ignore,
};

// Char carries the full UTF-8 sequence instead of a single byte so a
// non-ASCII key is counted as one keypress rather than several.
struct KeyEvent {
    KeyKind kind = KeyKind::Ignore;
    std::string text;
};
