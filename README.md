# keyrush

A fast full-screen terminal typing test written in C++, with live feedback, WPM, accuracy, and timed runs.

## Requirements

- A C++17 compiler
- `make`
- A Unix-like terminal (macOS or Linux)

## Build and run

```bash
make
./keyrush          # 25 words
./keyrush 50       # any count from 1 to 200
./keyrush -t 20s   # timed test with a live countdown
./keyrush 30 --punctuation --numbers
./keyrush main.go  # code test from a source file
./keyrush --text "To be, or not to be."
./keyrush 30 --words alpha,beta,gamma
./keyrush 30 --words-file words.txt
./keyrush --help
```

Terminal/CLI walkthrough with exact commands and sample inputs: [examples/](examples/README.md).

## Options

- `-t <seconds>`: timed mode, 1 to 300 seconds (`20` or `20s` works)
- `-p`, `--punctuation`: add punctuation and sentence capitals
- `-n`, `--numbers`: mix numbers into the text
- `--text <string>`: type exact custom prose, sentences, or poems (untimed)
- `--words <w1,w2,...>`: replace the generated word bank with custom words
- `--words-file <path>`: load custom words from a file
- `--seed <number>`: reproducible word sequence
- `--code <file>`: source file code test (same as positional file arg)
- `-h`, `--help`: show usage

## How it works

- The test runs in the terminal's alternate screen so your shell comes back clean.
- Spotlight Lane layout: one bold active word in the centre with spaced letters, the next word as a dim ghost preview on the left, and a telemetry rail on the right with live WPM, accuracy, and time.
- Typed letters turn cream, mistakes turn coral immediately, and the next target letter is highlighted amber. Backspace restores the expected glyph.
- Word mode shows word progress pips below the lane (compact bar for long runs); timed mode swaps them for a smoothly animated countdown bar and turns the timer coral in the last 5 seconds.
- In punctuation mode words get marks and sentences start capitalised.
- In numbers mode some words are replaced with random numbers from 1 to 999.
- Press space after each word to move to the next one.
- After finishing, press `R` or `Tab` to retry with fresh words.
- Esc or Ctrl+C quits. Arrow keys and other escape sequences are ignored instead of quitting.
- Window resize redraws the layout to fit.

## Code mode

`./keyrush path/to/file` turns a source file into a typing test that preserves real symbols and indentation:

- Tabs expand to 4-column tab stops; trailing spaces and outer blank lines are trimmed
- Spaces are shown as `·`, newlines as `↵`, and line numbers sit in a gutter
- File line breaks are preserved as written; long active lines scroll horizontally and the viewport scrolls vertically as you type
- `Enter` types a newline and automatically fills the next line's leading indentation so the cursor lands on the first real character; `Tab` still fills indentation manually if needed
- Progress is saved per file under `$XDG_STATE_HOME/keyrush` (or `~/.local/state/keyrush`, override with `KEYRUSH_STATE_DIR`), so rerunning the same file resumes where you left off; finishing, retrying, or editing the file clears stale saves
- Code mode is untimed and works with non-numeric file paths or `--code <file>`
- Files must be valid UTF-8 text and under 4000 bytes after formatting; binary, empty, and malformed-UTF-8 files fail with a clear error
- Completion is line/char based and shows the same telemetry rail and centered results card

## Custom text and word banks

- `--text "..."` types an exact text target in the normal word Spotlight Lane, good for sentences, quotes, and poems
  - Spaces/tabs collapse to single spaces, line ends are trimmed, outer blank lines drop, and internal blank lines survive as extra Enter presses
  - UTF-8 is supported; newlines are typed with `Enter` and shown as `↵` on the trailing cursor cell
  - Untimed, max 4000 bytes after formatting; cannot combine with word count, `-t`, `-p`, `-n`, or a code file
- `--words word1,word2,...` replaces the random word bank with a comma-separated custom list
  - Works with word count, `-t`, punctuation, numbers, and `--seed`
  - Entries cannot contain spaces; combine with `--text` or a code file is rejected
- `--words-file path` loads the same word bank from a text file split on spaces, tabs, commas, or newlines
  - Supports UTF-8 entries, rejects empty/binary/oversized files, and cannot combine with `--words`, `--text`, or a code file

## Results

- **WPM:** correct characters divided by 5, per minute, timed from your first key
- **Accuracy:** share of keypresses that were right
- **Time:** seconds taken to finish (or the timed duration)
- In timed mode the text keeps extending as you type and the test ends at the deadline.

## Web UI

A static, dependency-free rich UI lives in `web/` with no build step:

```bash
make web-serve
# open http://localhost:8080
```

The web UI mirrors the terminal's Spotlight Lane layout in a richer browser presentation: large active word, left ghost preview, right telemetry rail, progress pips or countdown lane, ink/ember palette, toolbar controls, and an animated halo toggle. Press `Tab` to restart, `Backspace` to fix a mistake, and `Enter` on results for a new test.

## Tests

```bash
make test       # C++ unit tests
make web-test   # web game logic tests (requires Node)
```

C++ tests cover argument parsing, code source loading and normalization, code mode typing/indent assist, custom text formatting and typing, custom word banks, stats math, word generation, UTF-8 input, escape sequence handling, word lane indexing, code line wrapping, render layout, and game state transitions. Web tests cover the static UI's generator, stats, word lane indexing, and game state logic.

## License

Released under the [MIT License](LICENSE).
