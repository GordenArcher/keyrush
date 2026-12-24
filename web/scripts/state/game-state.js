import { WordGenerator } from "../game/words/word-generator.js";
import { computeAccuracy, computeWpm } from "../game/stats/stats.js";

const WORDS = "words";
const TIME = "time";
// Timed runs need buffer ahead of the cursor so the text never runs out in the
// middle of a fast test. Extension only tops up when remaining text gets short,
// keeping the generated stream identical for a given seed and duration.
const TIMED_START_WORDS = 80;
const TIMED_LOOKAHEAD_CHARS = 200;
const DEFAULT_WORD_COUNT = 25;
const DEFAULT_DURATION_SECONDS = 30;
const MS_PER_SECOND = 1000;

// Owns all mutable typing-test state. Time comes in as an argument so the UI
// loop controls the clock and tests can advance it deterministically.
export class GameState {
  constructor({
    mode = WORDS,
    wordCount = DEFAULT_WORD_COUNT,
    durationSeconds = DEFAULT_DURATION_SECONDS,
    punctuation = false,
    numbers = false,
    seed,
  } = {}) {
    this.mode = mode;
    this.wordCount = wordCount;
    this.durationSeconds = durationSeconds;
    // Passing undefined lets WordGenerator pick a fresh random seed per test.
    this.generator = new WordGenerator({ seed, punctuation, numbers });
    this.text = "";
    this.typed = [];
    this.keys = 0;
    this.mistakes = 0;
    this.started = false;
    this.finished = false;
    this.startTime = 0;
    this.finishTime = 0;
    this.buildText();
  }

  // Timed runs start with a larger block than word runs because the target is
  // time, not word count; extension handles long durations on demand.
  buildText() {
    const count = this.mode === TIME ? TIMED_START_WORDS : this.wordCount;
    this.text = this.generator.makeText(count);
  }

  // Applies one key at the caller's timestamp. Clock starts on the first
  // printable key so reading the screen before typing is not penalised.
  typeChar(char, now) {
    if (this.finished) return;
    // Check deadline before accepting input so a late key cannot extend the run.
    this.tick(now);
    if (this.finished) return;

    if (!this.started) {
      this.started = true;
      this.startTime = now;
    }

    const index = this.typed.length;
    const expected = this.text[index];
    const correct = index < this.text.length && char === expected;
    this.keys += 1;
    // Count mistakes on press, before backspace can repair them, so accuracy
    // reflects raw typing rather than the final text.
    if (!correct) this.mistakes += 1;
    this.typed.push(char);

    if (this.mode === WORDS) {
      // Word mode has a fixed target; reaching its length freezes the finish
      // time so the results screen cannot keep changing.
      if (this.typed.length >= this.text.length) {
        this.finished = true;
        this.finishTime = now;
      }
    } else {
      // Timed mode has no fixed end position, so keep text ahead of the cursor
      // and let tick handle the deadline.
      this.appendWordsIfNeeded();
    }
  }

  // Removes the last typed character without touching counters; accuracy is
  // defined on raw presses so corrections still cost points. Frozen results
  // ignore backspace so the displayed score cannot mutate.
  backspace() {
    if (this.finished || this.typed.length === 0) return;
    this.typed.pop();
  }

  // Called on every animation frame and before accepting a key. Only timed runs
  // can finish from the clock; word runs finish inside typeChar.
  tick(now) {
    if (!this.started || this.finished || this.mode !== TIME) return;
    const durationMs = this.durationSeconds * MS_PER_SECOND;
    if (now - this.startTime >= durationMs) {
      this.finished = true;
      // Pin finish to the exact deadline so time and WPM do not depend on how
      // coarsely requestAnimationFrame polled.
      this.finishTime = this.startTime + durationMs;
    }
  }

  // Resets transient fields for a retry while keeping the generator moving so
  // a retry gets fresh words. Timestamps clear so elapsed is zero until typing.
  restart() {
    this.typed = [];
    this.keys = 0;
    this.mistakes = 0;
    this.started = false;
    this.finished = false;
    this.startTime = 0;
    this.finishTime = 0;
    this.buildText();
  }

  // Counts matching prefix characters by index; typed can be shorter than text
  // in timed runs and may contain multi-code-unit keys, which compare unequal.
  correctChars() {
    const limit = Math.min(this.text.length, this.typed.length);
    let correct = 0;
    for (let i = 0; i < limit; i += 1) {
      if (this.typed[i] === this.text[i]) correct += 1;
    }
    return correct;
  }

  accuracy() {
    return computeAccuracy(this.keys, this.mistakes);
  }

  // Finished runs use the stored finish time so results stay stable while the
  // player reads them. Running time clamps to duration so a late frame never
  // shows a negative countdown.
  elapsedSeconds(now) {
    if (!this.started) return 0;
    if (this.finished) {
      return (this.finishTime - this.startTime) / MS_PER_SECOND;
    }
    let elapsed = (now - this.startTime) / MS_PER_SECOND;
    if (elapsed < 0) elapsed = 0;
    if (this.mode === TIME && elapsed > this.durationSeconds) {
      return this.durationSeconds;
    }
    return elapsed;
  }

  remainingSeconds(now) {
    if (this.mode !== TIME) return 0;
    return Math.max(0, this.durationSeconds - this.elapsedSeconds(now));
  }

  // Live WPM recalculates from the correct prefix so backspacing a wrong glyph
  // changes the number immediately instead of waiting for the final result.
  wpm(now) {
    return computeWpm(this.correctChars(), this.elapsedSeconds(now));
  }

  appendWordsIfNeeded() {
    while (this.text.length - this.typed.length < TIMED_LOOKAHEAD_CHARS) {
      // nextToken keeps punctuation, capitals, and numbers flowing into the
      // extension consistently with makeText's single-space separation.
      this.text += " " + this.generator.nextToken();
    }
  }
}
