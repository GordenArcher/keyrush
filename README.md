# keyrush

A fast terminal typing test written in C++, with live feedback, WPM and accuracy.

## Requirements

- A C++17 compiler
- `make`
- A Unix-like terminal (macOS or Linux)

## Build and run

```bash
make
./keyrush        # 25 words
./keyrush 50     # any count from 1 to 200
```

## How it works

- Type the grey text. Correct characters turn green, mistakes get a red background.
- Press space at the end of each line.
- Backspace fixes mistakes, but they still count against accuracy.
- Esc or Ctrl+C quits.

## Results

- **WPM:** correct characters divided by 5, per minute, timed from your first key
- **Accuracy:** share of keypresses that were right
- **Time:** seconds taken to finish

## License

Released under the [MIT License](LICENSE).
