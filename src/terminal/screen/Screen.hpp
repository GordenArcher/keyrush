#pragma once

#include <iostream>
#include <string_view>

// Owns the alternate screen buffer and cursor visibility. Both must be
// undone in the destructor or the user's shell is left on a blank screen with
// no cursor after any exit path.
class Screen {
public:
    Screen() {
        // Entering the alt buffer before the first draw keeps the test off the
        // user's scrollback so quitting restores the shell exactly as it was.
        std::cout << ENTER_ALT_SCREEN << HIDE_CURSOR << std::flush;
    }

    ~Screen() {
        // Show the cursor before leaving the alt buffer because some terminals
        // reset cursor state when switching buffers.
        std::cout << SHOW_CURSOR << LEAVE_ALT_SCREEN << std::flush;
    }

    // Non-copyable because a duplicated guard would send duplicate leave and
    // cursor-show sequences on destruction.
    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;

private:
    static constexpr std::string_view ENTER_ALT_SCREEN = "\033[?1049h";
    static constexpr std::string_view LEAVE_ALT_SCREEN = "\033[?1049l";
    static constexpr std::string_view HIDE_CURSOR = "\033[?25l";
    static constexpr std::string_view SHOW_CURSOR = "\033[?25h";
};
