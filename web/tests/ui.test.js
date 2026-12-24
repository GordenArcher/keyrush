import test from "node:test";
import assert from "node:assert/strict";

import {
  buildTokens,
  findActiveTokenIndex,
} from "../scripts/ui/focus-view/lane-model.js";

test("lane tokens map characters and separator spaces", () => {
  const tokens = buildTokens("by cat, 42");
  assert.deepEqual(tokens, [
    { text: "by", start: 0, end: 2 },
    { text: "cat,", start: 3, end: 7 },
    { text: "42", start: 8, end: 10 },
  ]);
});

test("lane tokens handle empty and single-word text", () => {
  assert.deepEqual(buildTokens(""), []);
  assert.deepEqual(buildTokens("night"), [{ text: "night", start: 0, end: 5 }]);
});

test("active token keeps the trailing space on the finished word", () => {
  const tokens = buildTokens("by cat");
  assert.equal(findActiveTokenIndex(tokens, 0), 0);
  assert.equal(findActiveTokenIndex(tokens, 1), 0);
  // Cursor index 2 is the space between words, still part of the first word.
  assert.equal(findActiveTokenIndex(tokens, 2), 0);
  // Index 3 is the first character of the next word.
  assert.equal(findActiveTokenIndex(tokens, 3), 1);
  assert.equal(findActiveTokenIndex(tokens, 5), 1);
});

test("active token handles empty token list", () => {
  assert.equal(findActiveTokenIndex([], 0), -1);
});
