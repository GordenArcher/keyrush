import { WORDS } from "./words.js";

// Percentages match the terminal generator so both modes feel the same when
// punctuation or numbers are enabled.
const NUMBER_CHANCE = 0.15;
const PUNCTUATION_CHANCE = 0.25;
const PUNCTUATION_SUFFIXES = [",", ".", "!", "?", ";", ":"];
const NUMBER_MAX = 999;
const UINT32_RANGE = 0xffffffff;

// mulberry32 is tiny and deterministic from a 32-bit seed. Math.random cannot
// be seeded, and a dependency-free PRNG keeps tests and retries reproducible.
const createRng = (seed) => {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let t = state;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
};

// Crypto gives fresh text per test without relying on Math.random quality;
// the clock fallback keeps this working in older test environments.
export const randomSeed = () => {
  if (globalThis.crypto && typeof globalThis.crypto.getRandomValues === "function") {
    const buffer = new Uint32Array(1);
    globalThis.crypto.getRandomValues(buffer);
    return buffer[0];
  }
  return (Date.now() ^ Math.floor(Math.random() * UINT32_RANGE)) >>> 0;
};

// Owns the token stream for one test. Timed mode extends the same stream as
// the player advances, so the generator state must survive beyond makeText.
export class WordGenerator {
  // Explicit seed keeps word ordering testable. Options default off so plain
  // mode does not roll extra numbers and keeps the same stream across toggles.
  // Custom words replace the compiled bank when provided.
  constructor({
    seed = randomSeed(),
    punctuation = false,
    numbers = false,
    customWords = [],
  } = {}) {
    this.random = createRng(seed);
    this.punctuation = punctuation;
    this.numbers = numbers;
    this.words = customWords.length > 0 ? customWords : WORDS;
    // Starts true so punctuation mode opens with a capital letter like prose.
    this.capitalizeNext = true;
  }

  nextInt(maxExclusive) {
    // Range is fixed by the word list and number bounds, so one multiply is
    // enough for a typing test; no cryptographic uniformity needed here.
    return Math.floor(this.random() * maxExclusive);
  }

  nextWord() {
    return this.words[this.nextInt(this.words.length)];
  }

  // Generates one typed chunk for harder modes. Plain mode returns the raw
  // word without extra rolls so toggling options does not disturb seeds that
  // only rely on word picks.
  nextToken() {
    if (this.numbers && this.random() < NUMBER_CHANCE) {
      // The number takes the sentence-start slot; clearing the flag keeps the
      // next word lowercase instead of capitalising mid-sentence.
      this.capitalizeNext = false;
      return String(this.nextInt(NUMBER_MAX) + 1);
    }

    let word = this.nextWord();
    if (this.punctuation) {
      // Sentence capitals match prose: first word and after . ! ? get uppercase.
      if (this.capitalizeNext) {
        word = word.charAt(0).toUpperCase() + word.slice(1);
        this.capitalizeNext = false;
      }
      if (this.random() < PUNCTUATION_CHANCE) {
        const suffix = PUNCTUATION_SUFFIXES[this.nextInt(PUNCTUATION_SUFFIXES.length)];
        word += suffix;
        this.capitalizeNext = suffix === "." || suffix === "!" || suffix === "?";
      }
    }
    return word;
  }

  // Words are joined with single spaces; wrapping happens in the DOM based on
  // the actual viewport width rather than baked newlines.
  makeText(wordCount) {
    const tokens = [];
    for (let i = 0; i < wordCount; i += 1) {
      tokens.push(this.nextToken());
    }
    return tokens.join(" ");
  }
}
