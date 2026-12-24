#include <chrono>
#include <iostream>
#include <string>

#include "cli/args/Args.hpp"
#include "cli/usage/Usage.hpp"
#include "game/state/GameState.hpp"
#include "game/words/WordPicker.hpp"
#include "input/keys/KeyReader.hpp"
#include "terminal/raw-mode/RawMode.hpp"
#include "terminal/render/Render.hpp"
#include "terminal/screen/Screen.hpp"
#include "terminal/signals/Signals.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace {

// 100ms keeps the timed countdown smooth without redrawing at full frame rate.
constexpr int POLL_TIMEOUT_MS = 100;

// R on the results screen means retry. Tab is accepted too because it is a
// common "next" convention and does not conflict with typing.
bool isRestartKey(const KeyEvent& event) {
    if (event.kind == KeyKind::Tab) return true;
    // Only r/R retry; Enter and space stay out so a stray key after finishing
    // does not wipe the result the player is still reading.
    return event.kind == KeyKind::Char &&
           (event.text == "r" || event.text == "R");
}

}

// Owns the terminal session lifetime and input dispatch loop. All scoring and
// state transitions live in GameState; main only decides when to redraw.
int main(int argc, char** argv) {
    const ParseResult parsed = parseArgs(argc, argv);
    // Parse errors go to stderr with a non-zero exit so scripts can tell bad
    // flags from a normal quit.
    if (!parsed.ok) {
        std::cerr << "error: " << parsed.error << "\n"
                  << "run 'keyrush --help' for usage\n";
        return 1;
    }
    // Help exits before the tty check so it works in pipes and non-interactive
    // shells.
    if (parsed.args.showHelp) {
        std::cout << USAGE_TEXT;
        return 0;
    }
    // Raw mode and terminal size ioctl both need a real tty; refusing early
    // avoids garbled output when input is piped in.
    if (!isatty(STDIN_FILENO)) {
        std::cerr << "keyrush needs a real terminal\n";
        return 1;
    }

    GameConfig config;
    config.timed = parsed.args.mode == Args::Mode::Timed;
    config.wordCount = parsed.args.wordCount;
    config.durationSeconds = parsed.args.durationSeconds;
    config.text.punctuation = parsed.args.punctuation;
    config.text.numbers = parsed.args.numbers;
    // Default seed mixes device and clock randomness; --seed overrides it for
    // reproducible runs.
    config.seed = parsed.args.hasSeed ? parsed.args.seed : randomSeed();
    GameState game(config);

    // Presentation state only; toggling halo or showing option badges never
    // restarts the test or touches scoring.
    render::RenderOptions renderOptions;
    renderOptions.halo = parsed.args.halo;
    renderOptions.punctuation = parsed.args.punctuation;
    renderOptions.numbers = parsed.args.numbers;

    // Declaration order matters: Screen leaves the alternate buffer before
    // RawMode restores termios when main exits or returns early.
    RawMode raw;
    Screen screen;
    // Handlers are installed after the RAII terminal guards so signal flags
    // only affect the loop below and cleanup still runs on normal unwinding.
    signals::install();
    KeyReader reader(STDIN_FILENO);

    TerminalSize size = getTerminalSize();
    bool dirty = true;
    while (!signals::quitRequested()) {
        // Resize handler only sets a flag; querying ioctl and re-wrapping here
        // keeps the signal handler async-safe.
        if (signals::resizeRequested()) {
            signals::clearResize();
            size = getTerminalSize();
            dirty = true;
        }

        const auto now = GameState::Clock::now();
        const bool wasFinished = game.finished();
        game.tick(now);
        // The deadline can trip on an idle tick with no key event. Without
        // this the results screen would never be drawn for timed tests.
        if (game.finished() != wasFinished) dirty = true;

        const std::optional<KeyEvent> event = reader.next(POLL_TIMEOUT_MS);
        if (event) {
            // Quit keys are checked before finished handling so Esc always
            // leaves the results screen rather than being ignored as a non-r.
            if (event->kind == KeyKind::Escape || event->kind == KeyKind::CtrlC) {
                break;
            }
            // Backtick is never part of generated text, so it works as the
            // terminal equivalent of the web halo toolbar toggle.
            if (event->kind == KeyKind::Char && event->text == "`") {
                renderOptions.halo = !renderOptions.halo;
                dirty = true;
            } else if (game.finished()) {
                // Results screen ignores typing keys; only retry resets state.
                if (isRestartKey(*event)) {
                    game.restart();
                    dirty = true;
                }
            } else if (event->kind == KeyKind::Backspace) {
                game.backspace();
                dirty = true;
            } else if (event->kind == KeyKind::Char) {
                game.typeChar(event->text, now);
                dirty = true;
            }
        }

        // The countdown and live WPM only move while a timed test is running.
        // Word tests redraw on keypress, resize, and finish instead.
        if (game.timed() && game.started() && !game.finished()) dirty = true;

        // Redraw is batched behind dirty so idle poll timeouts do not waste
        // frames, while timed runs keep refreshing once per poll tick.
        if (dirty) {
            render::draw(game, size, now, renderOptions);
            dirty = false;
        }
    }
    return 0;
}
