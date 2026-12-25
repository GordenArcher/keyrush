# keyrush terminal / CLI walkthrough

A guided tour of the **terminal CLI** from first run to every mode. The web
fallback is separate and documented in the main README. Run all commands from
the repository root. Press `Esc` or `Ctrl+C` any time to leave a test; on the
results screen press `R` or `Tab` to retry.

## 1. Build and run your first test

```bash
make
./keyrush
```

What happens:

- The terminal switches to a full-screen Spotlight Lane.
- Top-left shows `keyrush`; top-right shows `@ # 25 words` (the `@` and `#`
  badges stay dim until punctuation or numbers are enabled).
- The current word is bold and spaced in the center, the next word appears as a
  dim `NEXT →` ghost on the left, and WPM / ACC / TIME sit on the right.
- Progress pips run along the bottom; the hint row shows `tab restart`,
  `backspace fix`, and `esc quit`.

What to do:

- Type the highlighted word. Correct letters turn green, a wrong key keeps the
  expected letter visible in coral, and the next target letter is amber.
- Press `Space` after the last letter of a word to advance to the next one.
- `Backspace` fixes the last key, but the mistake still counts against accuracy.
- When the last word finishes, the results card shows WPM, accuracy, time, and
  correct characters. Press `R` or `Tab` to retry with fresh words.

## 2. Choose how many words

```bash
./keyrush 50
```

The same lane starts with 50 words. Counts from 1 to 200 work. At 50 words the
bottom pips switch to a compact progress bar plus a `done/total` index.

## 3. Harder text

```bash
./keyrush 40 --punctuation --numbers
```

- `--punctuation` (or `-p`) adds `, . ! ? ; :` and capitalizes sentence starts.
- `--numbers` (or `-n`) replaces some words with random numbers from 1 to 999.
- The `@` and `#` badges in the header light up amber to show they are active.
- Type capitals with Shift and punctuation exactly as shown.

## 4. Timed test

```bash
./keyrush -t 20s
```

What happens:

- The header shows `20s timed`; the right rail shows `LEFT` counting down from
  `20.0s`, and the bottom row becomes a smooth progress bar.
- The clock starts on your first key, not when the app opens.
- The countdown turns coral during the final 5 seconds.
- When it reaches zero the results card appears automatically.

`-t` takes 1 to 300 seconds; `20` and `20s` are both accepted.

## 5. Reproducible tests

```bash
./keyrush 25 --seed 42
```

Running the same seeded command produces the same word sequence every time. On
retry the seeded generator continues forward, so retries still get fresh words.

## 6. Type a real source file (code mode)

This example uses `examples/code-mode/main.go`:

```go
package main

import "fmt"

func main() {
	values := []int{1, 2, 3}
	total := 0
	for _, value := range values {
		total += value
	}
	fmt.Println("total:", total)
}
```

Run it with the positional form or the explicit flag:

```bash
./keyrush examples/code-mode/main.go
./keyrush --code examples/code-mode/main.go
```

What happens:

- The header shows `main.go`; the lane is replaced by a code viewport spanning
  the center while the telemetry rail stays on the right.
- Every line gets a number and gutter (`1 │`).
- Spaces render as `·` so indentation is visible and countable.
- Newlines render as `↵` at the end of each line.
- The active line is bright, surrounding lines are dim, and the next character
  is amber.
- File line breaks are preserved as written; long lines are not soft-wrapped.
  The active line scrolls horizontally around the cursor and the viewport
  scrolls vertically as you move through the file.
- The bottom progress bar includes the current line / total lines.

What to type:

- Type the code exactly, including `:=`, `{`, `}`, `[]`, `:=`, and quotes.
- Press `Enter` when you reach `↵` to type a newline. On indented lines the
  spaces are filled automatically after the newline, so the cursor jumps to the
  first real character of the next line.
- `Tab` still fills the remaining leading indentation manually if needed.
  Mid-line `Tab` does nothing.
- `Backspace` fixes the last key; mistakes still count against accuracy.
- Finish the file to reach results; `R` or `Tab` retries with the same file.

Leaving and resuming a long file:

- Your place is saved automatically per file under
  `~/.local/state/keyrush` (override with `KEYRUSH_STATE_DIR`).
- Press `Esc` to quit mid-file, then run the same command again: the file opens
  at the saved cursor with earlier lines completed and session WPM starting
  fresh.
- Finishing or retrying clears the saved place; editing the file invalidates a
  stale save automatically.

Rules to know:

- Files must be valid UTF-8 text under 4000 bytes after formatting.
- Tabs expand to 4-column tab stops; CRLF becomes LF.
- Trailing spaces and outer blank lines are trimmed; internal blank lines stay.
- Binary, empty, malformed-UTF-8, and oversized files print an error.
- Code mode is untimed and cannot combine with a word count, `-t`, `-p`, `-n`,
  `--text`, `--words`, or `--words-file`.

Try an error too:

```bash
./keyrush does-not-exist.cpp
```

## 7. Type custom text (sentences, quotes, poems)

One sentence:

```bash
./keyrush --text "The quick brown fox jumps over the lazy dog."
```

A poem from `examples/custom-text/poem.txt`:

```text
Small keys tap the quiet night,
rows of letters catching light.
Type a line and watch it grow,
then press Enter, nice and slow.
```

```bash
./keyrush --text "$(cat examples/custom-text/poem.txt)"
```

What happens:

- The normal word Spotlight Lane opens with the header label `custom`.
- Your punctuation and capitals are preserved exactly.
- Spaces and tabs collapse to single spaces; line ends are trimmed; outer blank
  lines drop while inner blank lines remain.
- A newline is typed with `Enter`; when the next key is a newline the trailing
  cursor cell shows `↵`.
- UTF-8 characters such as `Café` work as single characters.
- Custom text is untimed, max 4000 bytes, and cannot combine with a word count,
  `-t`, `-p`, `-n`, a code file, or custom word-bank flags.

## 8. Use a custom word bank file

`examples/custom-words/words.txt` contains one word per line:

```text
apple
bridge
candle
dolphin
ember
forest
garden
harbor
island
jungle
lantern
meadow
```

```bash
./keyrush 25 --words-file examples/custom-words/words.txt --seed 42
```

What happens:

- The normal word lane starts with 25 words drawn only from that file.
- `--words-file` splits entries on spaces, tabs, commas, or newlines, so a
  single comma-separated line works too.
- Files may contain UTF-8 words; empty, binary, invalid-UTF-8, or oversized
  files print an error.
- It works with word count, `-t`, `-p`, `-n`, and `--seed`, and cannot combine
  with `--words`, `--text`, or a code file.

## 9. Use an inline custom word bank

```bash
./keyrush 15 --words apple,banana,cherry,delta
./keyrush -t 30s --words apple,banana,cherry --punctuation
```

`--words` takes a comma-separated list with no spaces inside each entry. It
works anywhere the generated word bank works, including timed runs, punctuation,
numbers, and seeds.

## 10. Help and keys

```bash
./keyrush --help
```

| Key | Action |
| --- | --- |
| Type | Type the highlighted target |
| `Space` / `Enter` | Advance after a word in word/custom-text mode |
| `Enter` | Type a newline and auto-fill next-line indentation in code/custom-text mode |
| `Tab` | Fill leading indentation manually in code/custom-text mode; retry on results |
| `Backspace` | Fix the last key (still costs accuracy) |
| `R` / `Tab` | Retry from the results screen |
| `Esc` / `Ctrl+C` | Quit |
| Arrow keys | Ignored |
