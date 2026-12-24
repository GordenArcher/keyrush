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
./keyrush --help
```

## Options

- `-t <seconds>`: timed mode, 1 to 300 seconds (`20` or `20s` works)
- `-p`, `--punctuation`: add punctuation and sentence capitals
- `-n`, `--numbers`: mix numbers into the text
- `--halo`, `--no-halo`: show or hide the amber active-word halo (default on)
- `--seed <number>`: reproducible word sequence
- `-h`, `--help`: show usage

## How it works

- The test runs in the terminal's alternate screen so your shell comes back clean.
- Spotlight Lane layout: one bold active word in the centre with spaced letters, the next word as a dim ghost preview on the left, and a telemetry rail on the right with live WPM, accuracy, and time.
- Typed letters turn cream, mistakes turn coral immediately, and the caret underlines the next target character.
- Word mode shows word progress pips below the lane; timed mode swaps them for a countdown bar and turns the timer coral in the last 5 seconds.
- The amber halo behind the active word is on by default. Toggle it with `--no-halo` or press the backtick key mid-test without restarting.
- In punctuation mode words get marks and sentences start capitalised.
- In numbers mode some words are replaced with random numbers from 1 to 999.
- Press space after each word to move to the next one; Backspace fixes mistakes but still counts against accuracy.
- After finishing, press `R` or `Tab` to retry with fresh words.
- Esc or Ctrl+C quits. Arrow keys and other escape sequences are ignored instead of quitting.
- Window resize redraws the layout to fit.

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

C++ tests cover argument parsing, stats math, word generation, UTF-8 input, escape sequence handling, word lane indexing, render layout, and game state transitions. Web tests cover the static UI's generator, stats, word lane indexing, and game state logic.

## License

Released under the [MIT License](LICENSE).
