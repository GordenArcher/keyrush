import test from "node:test";
import assert from "node:assert/strict";

import { computeAccuracy, computeWpm } from "../scripts/game/stats/stats.js";
import { WORDS } from "../scripts/game/words/words.js";
import { WordGenerator } from "../scripts/game/words/word-generator.js";
import { GameState } from "../scripts/state/game-state.js";

const isPunctuationChar = (c) => ".,!?;:".includes(c);
const isAllDigits = (token) => token.length > 0 && [...token].every((c) => c >= "0" && c <= "9");

test("stats wpm uses five chars per word and guards zero elapsed", () => {
  assert.equal(computeWpm(250, 60), 50);
  assert.equal(computeWpm(100, 0), 0);
  assert.equal(computeWpm(100, -1), 0);
});

test("stats accuracy counts mistakes and guards zero keys", () => {
  assert.equal(computeAccuracy(10, 1), 90);
  assert.equal(computeAccuracy(10, 0), 100);
  assert.equal(computeAccuracy(0, 0), 0);
});

test("word generator is deterministic for a seed", () => {
  const first = new WordGenerator({ seed: 1234 });
  const second = new WordGenerator({ seed: 1234 });
  assert.equal(first.makeText(25), second.makeText(25));
});

test("word generator differs across seeds", () => {
  const first = new WordGenerator({ seed: 1 }).makeText(25);
  const second = new WordGenerator({ seed: 2 }).makeText(25);
  assert.notEqual(first, second);
});

test("plain word generator only emits bank words", () => {
  const text = new WordGenerator({ seed: 7 }).makeText(30);
  const tokens = text.split(" ");
  assert.equal(tokens.length, 30);
  for (const token of tokens) {
    assert.ok(WORDS.includes(token), `unexpected token: ${token}`);
  }
});

test("punctuation mode adds marks and starts capitalised", () => {
  const text = new WordGenerator({ seed: 42, punctuation: true }).makeText(80);
  assert.match(text[0], /[A-Z]/);
  assert.ok([...text].some(isPunctuationChar));
  assert.ok(![...text].some((c) => c >= "0" && c <= "9"));
});

test("numbers mode mixes 1-999 numbers", () => {
  const text = new WordGenerator({ seed: 7, numbers: true }).makeText(120);
  const tokens = text.split(" ");
  assert.equal(tokens.length, 120);
  let sawNumber = false;
  for (const token of tokens) {
    if (isAllDigits(token)) {
      sawNumber = true;
      const value = Number.parseInt(token, 10);
      assert.ok(value >= 1 && value <= 999);
    } else {
      assert.ok(WORDS.includes(token));
    }
  }
  assert.ok(sawNumber);
  assert.ok(![...text].some(isPunctuationChar));
});

test("harder modes stay deterministic per seed", () => {
  const options = { seed: 99, punctuation: true, numbers: true };
  const first = new WordGenerator(options).makeText(120);
  const second = new WordGenerator(options).makeText(120);
  assert.equal(first, second);
  assert.ok([...first].some((c) => c >= "0" && c <= "9"));
  assert.ok([...first].some(isPunctuationChar));
});

test("word game completes and computes stats", () => {
  const game = new GameState({ mode: "words", wordCount: 5, seed: 7 });
  const expectedLength = game.text.length;
  game.typeChar(game.text[0], 1000);
  assert.ok(game.started);
  assert.ok(!game.finished);
  for (let i = 1; i < expectedLength; i += 1) {
    game.typeChar(game.text[i], 11000);
  }
  assert.ok(game.finished);
  assert.equal(game.keys, expectedLength);
  assert.equal(game.mistakes, 0);
  assert.equal(game.accuracy(), 100);
  assert.equal(game.correctChars(), expectedLength);
  assert.equal(game.elapsedSeconds(11000), 10);
  assert.equal(game.wpm(11000), computeWpm(expectedLength, 10));
});

test("mistakes count at press time after backspace", () => {
  const game = new GameState({ mode: "words", wordCount: 1, seed: 11 });
  const expected = game.text[0];
  game.typeChar("z", 1000);
  assert.equal(game.keys, 1);
  assert.equal(game.mistakes, 1);
  game.backspace();
  assert.equal(game.typed.length, 0);
  assert.equal(game.mistakes, 1);
  game.typeChar(expected, 1000);
  assert.equal(game.keys, 2);
  assert.equal(game.mistakes, 1);
  assert.equal(game.accuracy(), 50);
});

test("timed mode counts down and finishes at deadline", () => {
  const game = new GameState({ mode: "time", durationSeconds: 20, seed: 3 });
  game.typeChar("a", 1000);
  assert.equal(game.remainingSeconds(1000), 20);
  game.tick(20900);
  assert.ok(!game.finished);
  assert.ok(game.remainingSeconds(20900) > 0.09);
  assert.ok(game.remainingSeconds(20900) < 0.11);
  game.tick(21000);
  assert.ok(game.finished);
  assert.equal(game.elapsedSeconds(21000), 20);
  assert.equal(game.remainingSeconds(21000), 0);
  const keysBefore = game.keys;
  game.typeChar("b", 21000);
  assert.equal(game.keys, keysBefore);
});

test("timed mode accepts a key just before the deadline", () => {
  const game = new GameState({ mode: "time", durationSeconds: 5, seed: 1 });
  game.typeChar("a", 1000);
  game.tick(5999);
  assert.ok(!game.finished);
  const keysBefore = game.keys;
  game.typeChar("b", 5999);
  assert.equal(game.keys, keysBefore + 1);
});

test("timed mode extends text while typing", () => {
  const game = new GameState({ mode: "time", durationSeconds: 20, seed: 3 });
  const initialSize = game.text.length;
  for (let i = 0; i < 600; i += 1) {
    const expected = game.text[game.typed.length];
    game.typeChar(expected, 1000);
  }
  assert.equal(game.typed.length, 600);
  assert.ok(game.text.length > initialSize);
  assert.equal(game.correctChars(), 600);
  assert.equal(game.mistakes, 0);
});

test("restart clears transient state and regenerates text", () => {
  const game = new GameState({ mode: "words", wordCount: 1, seed: 4 });
  while (!game.finished) {
    game.typeChar(game.text[game.typed.length], 1000);
  }
  game.restart();
  assert.ok(!game.finished);
  assert.ok(!game.started);
  assert.equal(game.typed.length, 0);
  assert.equal(game.keys, 0);
  assert.equal(game.mistakes, 0);
  assert.ok(game.text.length > 0);
});
