#pragma once

#include <termios.h>
#include <unistd.h>

// RAII so the terminal is restored on every exit path. Without this a quit
// mid-test leaves the shell with echo off.
class RawMode {
public:
    RawMode() {
        // Save original attributes first so the destructor has a complete
        // snapshot to restore even if any flag tweak fails below.
        tcgetattr(STDIN_FILENO, &original_);
        termios raw = original_;
        // ISIG off so Ctrl+C arrives as a byte and the destructor still runs.
        // VMIN/VTIME make read return as soon as a single byte is available.
        raw.c_lflag &= ~(ICANON | ECHO | ISIG);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    }

    // TCSAFLUSH drops any unread input so bytes typed during teardown do not
    // leak into the shell prompt after keyrush exits.
    ~RawMode() { tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_); }

    // Non-copyable because two instances would both hold stale termios
    // snapshots; whichever died second would restore the wrong state.
    RawMode(const RawMode&) = delete;
    RawMode& operator=(const RawMode&) = delete;

private:
    termios original_{};
};
