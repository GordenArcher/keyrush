#pragma once

#include <csignal>

// Signal handlers only set these flags. The main poll loop checks them so all
// cleanup still happens through normal stack unwinding (alternate screen,
// cursor, termios).
namespace signals {

inline volatile sig_atomic_t quitFlag = 0;
inline volatile sig_atomic_t resizeFlag = 0;

// Async-signal-safe by design: setting sig_atomic_t flags is all these
// handlers do. Alloc and restore work happens back on the normal loop path.
inline void handleQuit(int) { quitFlag = 1; }
inline void handleResize(int) { resizeFlag = 1; }

// Uses sigaction rather than signal() so SA_RESTART behaviour is explicit;
// poll must return EINTR on quit so the loop can leave promptly and unwind.
inline void install() {
    struct sigaction quitAction {};
    quitAction.sa_handler = handleQuit;
    sigemptyset(&quitAction.sa_mask);
    // No SA_RESTART so poll wakes immediately when a signal arrives.
    quitAction.sa_flags = 0;
    sigaction(SIGINT, &quitAction, nullptr);
    sigaction(SIGTERM, &quitAction, nullptr);
    sigaction(SIGHUP, &quitAction, nullptr);

    struct sigaction resizeAction {};
    resizeAction.sa_handler = handleResize;
    sigemptyset(&resizeAction.sa_mask);
    resizeAction.sa_flags = 0;
    // SIGWINCH only asks for a redraw; querying ioctl happens in the main
    // loop where it is safe to touch terminal state.
    sigaction(SIGWINCH, &resizeAction, nullptr);
}

// The main loop polls these flags between reads. resizeRequested stays set
// until the loop clears it after re-querying the terminal size.
inline bool quitRequested() { return quitFlag != 0; }
inline bool resizeRequested() { return resizeFlag != 0; }
inline void clearResize() { resizeFlag = 0; }

}
