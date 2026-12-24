#include <termios.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>

#include "words.hpp"

constexpr int DEFAULT_WORDS = 25;
constexpr int MAX_WORDS = 200;
constexpr int WORDS_PER_LINE = 10;
// Standard WPM definition, so scores compare with typing sites.
constexpr double CHARS_PER_WORD = 5.0;
constexpr char KEY_CTRL_C = 3;
constexpr char KEY_ESC = 27;
constexpr char KEY_BACKSPACE = 127;
constexpr char KEY_CTRL_H = 8;

// RAII so the terminal is restored on every exit path. Without this a quit
// mid-test leaves the shell with echo off.
struct RawMode {
    termios original{};
    RawMode() {
        tcgetattr(STDIN_FILENO, &original);
        termios raw = original;
        // ISIG off so Ctrl+C arrives as a byte and the destructor still runs
        raw.c_lflag &= ~(ICANON | ECHO | ISIG);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    }
    ~RawMode() { tcsetattr(STDIN_FILENO, TCSAFLUSH, &original); }
};

static std::string makeText(int count) {
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<size_t> pick(0, WORDS.size() - 1);
    std::string text;
    for (int i = 0; i < count; ++i) {
        // Lines are broken here so wrapping never depends on terminal width
        if (i > 0) text += (i % WORDS_PER_LINE == 0) ? "\n" : " ";
        text += WORDS[pick(rng)];
    }
    return text;
}

// Full redraw on every key. The text is tiny, and it avoids tracking the
// cursor by hand across lines.
static void render(const std::string& text, const std::string& typed) {
    std::string out = "\033[H\033[2Jkeyrush  (Esc to quit)\n\n";
    for (size_t i = 0; i < text.size(); ++i) {
        const bool newline = text[i] == '\n';
        if (i < typed.size()) {
            const bool ok = typed[i] == text[i] || (newline && typed[i] == ' ');
            out += ok ? "\033[32m" : "\033[41m";
        } else if (i == typed.size()) {
            out += "\033[4m";
        } else {
            out += "\033[90m";
        }
        // A line break needs a visible cell or the cursor disappears on it
        if (newline) out += " \033[0m\n";
        else out += std::string(1, text[i]) + "\033[0m";
    }
    std::cout << out << "\n" << std::flush;
}

int main(int argc, char** argv) {
    int count = argc > 1 ? std::atoi(argv[1]) : DEFAULT_WORDS;
    if (count < 1 || count > MAX_WORDS) {
        std::cerr << "usage: keyrush [1-" << MAX_WORDS << " words]\n";
        return 1;
    }
    if (!isatty(STDIN_FILENO)) {
        std::cerr << "keyrush needs a real terminal\n";
        return 1;
    }

    const std::string text = makeText(count);
    std::string typed;
    int keys = 0;
    int mistakes = 0;
    std::chrono::steady_clock::time_point start;

    {
        RawMode raw;
        render(text, typed);
        char c = 0;
        while (typed.size() < text.size() && read(STDIN_FILENO, &c, 1) == 1) {
            if (c == KEY_ESC || c == KEY_CTRL_C) return 0;
            if (c == KEY_BACKSPACE || c == KEY_CTRL_H) {
                if (!typed.empty()) typed.pop_back();
            } else {
                if (c == '\r' || c == '\n') c = ' ';
                if (static_cast<unsigned char>(c) < ' ') continue;
                // Clock starts on the first key so reading time is not counted
                if (keys == 0) start = std::chrono::steady_clock::now();
                const char want = text[typed.size()] == '\n' ? ' ' : text[typed.size()];
                ++keys;
                // Counted at press time, so fixing a typo still costs accuracy
                if (c != want) ++mistakes;
                typed += c;
            }
            render(text, typed);
        }
    }
    if (typed.size() < text.size()) return 0;

    const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
    const double minutes = elapsed.count() / 60.0;
    int correct = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        const char want = text[i] == '\n' ? ' ' : text[i];
        if (typed[i] == want) ++correct;
    }
    std::printf("\nWPM: %.1f\nAccuracy: %.1f%%\nTime: %.1fs\n",
                correct / CHARS_PER_WORD / minutes,
                100.0 * (keys - mistakes) / keys,
                elapsed.count());
}