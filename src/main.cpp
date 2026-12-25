#include <chrono>
#include <iostream>
#include <string>

#include "cli/args/Args.hpp"
#include "cli/usage/Usage.hpp"
#include "code/progress/CodeProgressStore.hpp"
#include "code/source/CodeSource.hpp"
#include "game/state/GameState.hpp"
#include "text/custom/CustomText.hpp"
#include "text/words/WordListFile.hpp"
#include "game/words/WordPicker.hpp"
#include "input/keys/KeyReader.hpp"
#include "terminal/raw-mode/RawMode.hpp"
#include "terminal/render/Render.hpp"
#include "terminal/screen/Screen.hpp"
#include "terminal/signals/Signals.hpp"
#include "terminal/size/TerminalSize.hpp"

namespace {

// 100ms is enough idle wakeup to notice signals and clock ticks without
// redrawing static screens. Once a timed run starts, poll faster so the
// countdown, progress bar, and WPM meter advance smoothly.
constexpr int POLL_TIMEOUT_MS = 100;
constexpr int TIMED_POLL_TIMEOUT_MS = 33;

// R on the results screen means retry. Tab is accepted too because it is a
// common "next" convention and does not conflict with typing.
bool isRestartKey(const KeyEvent& event) {
    if (event.kind == KeyKind::Tab) return true;
    // Only r/R retry; Enter and space stay out so a stray key after finishing
    // does not wipe the result the player is still reading.
    return event.kind == KeyKind::Char &&
           (event.text == "r" || event.text == "R");
}

// Header shows only the file basename; full paths are noisy and often longer
// than the lane summary width.
std::string baseName(const std::string& path) {
    const size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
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
    CodeLoadResult codeLoad;
    if (!parsed.args.codePath.empty()) {
        // Load before the tty check so file errors show up even when commands
        // are run through scripts or test harnesses.
        codeLoad = loadCodeSource(parsed.args.codePath);
        if (!codeLoad.ok) {
            std::cerr << "error: " << codeLoad.error << "\n";
            return 1;
        }
    }
    TextResult customLoad;
    if (parsed.args.hasCustomText) {
        customLoad = prepareCustomText(parsed.args.customText);
        if (!customLoad.ok) {
            std::cerr << "error: " << customLoad.error << "\n";
            return 1;
        }
    }
    WordListResult wordsLoad;
    if (!parsed.args.wordsFilePath.empty()) {
        wordsLoad = loadWordListFile(parsed.args.wordsFilePath);
        if (!wordsLoad.ok) {
            std::cerr << "error: " << wordsLoad.error << "\n";
            return 1;
        }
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
    if (!parsed.args.customWords.empty()) {
        config.customWords = parsed.args.customWords;
    } else if (!parsed.args.wordsFilePath.empty()) {
        config.customWords = wordsLoad.words;
    }
    if (!parsed.args.codePath.empty()) {
        config.code = true;
        config.sourceText = codeLoad.text;
        config.codeName = baseName(parsed.args.codePath);
    } else if (parsed.args.hasCustomText) {
        config.custom = true;
        config.sourceText = customLoad.text;
    }
    GameState game(config);

    // Long files can be finished across sessions. Restore only a valid saved
    // cursor that belongs to the current file content; stale saves are cleared.
    if (config.code) {
        const CodeProgress saved = code_progress::loadCodeProgress(
            parsed.args.codePath, config.sourceText);
        if (saved.found && saved.cursor > 0 &&
            saved.cursor < game.charCount()) {
            game.restoreProgress(saved.cursor);
        } else if (saved.found) {
            code_progress::clearCodeProgress(parsed.args.codePath);
        }
    }
    const auto saveCodePlace = [&]() {
        if (!config.code) return;
        if (game.finished() || game.typed().empty()) {
            code_progress::clearCodeProgress(parsed.args.codePath);
        } else {
            code_progress::saveCodeProgress(parsed.args.codePath,
                                            config.sourceText,
                                            game.typed().size());
        }
    };

    // Presentation state only; option badges mirror CLI flags and never
    // restart the test or touch scoring.
    render::RenderOptions renderOptions;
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

        const bool timedRunning =
            game.timed() && game.started() && !game.finished();
        const std::optional<KeyEvent> event =
            reader.next(timedRunning ? TIMED_POLL_TIMEOUT_MS : POLL_TIMEOUT_MS);
        if (event) {
            // Quit keys are checked before finished handling so Esc always
            // leaves the results screen rather than being ignored as a non-r.
            if (event->kind == KeyKind::Escape || event->kind == KeyKind::CtrlC) {
                break;
            }
            if (game.finished()) {
                // Results screen ignores typing keys; only retry resets state.
                if (isRestartKey(*event)) {
                    game.restart();
                    dirty = true;
                }
            } else if (event->kind == KeyKind::Tab) {
                // In exact-text modes Tab fills the rest of the current line's
                // leading spaces; generated word mode ignores Tab until results.
                if (game.code() || game.custom()) {
                    game.fillIndentation(now);
                    dirty = true;
                }
            } else if (event->kind == KeyKind::Backspace) {
                game.backspace();
                dirty = true;
            } else if (event->kind == KeyKind::Enter) {
                // Code/custom text types a real newline and auto-fills the next
                // line's indentation; generated word mode maps Enter to space.
                if (game.code() || game.custom()) {
                    game.enterNewline(now);
                } else {
                    game.typeChar(" ", now);
                }
                dirty = true;
            } else if (event->kind == KeyKind::Char) {
                game.typeChar(event->text, now);
                dirty = true;
            }
            // Persist code cursor after every handled key so quitting or a
            // terminal drop keeps the current place.
            if (config.code) saveCodePlace();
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
