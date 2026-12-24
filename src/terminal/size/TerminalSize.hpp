#pragma once

#include <sys/ioctl.h>
#include <unistd.h>

// Fallback keeps output readable when the terminal size cannot be queried,
// matching the classic 80x24 default.
struct TerminalSize {
    int cols = 80;
    int rows = 24;
};

// Queries stdout because render measures character cells on the output
// terminal, not stdin. A failed ioctl or a 0x0 pseudo-terminal falls back to
// the struct defaults instead of breaking wrapping math with zero dimensions.
inline TerminalSize getTerminalSize() {
    winsize window{};
    // Some newly opened pseudo-terminals report zero dimensions until the
    // first resize event, so treat non-positive values as unavailable.
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) == 0 &&
        window.ws_col > 0 && window.ws_row > 0) {
        return TerminalSize{static_cast<int>(window.ws_col),
                            static_cast<int>(window.ws_row)};
    }
    return TerminalSize{};
}
