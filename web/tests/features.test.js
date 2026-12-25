import test from "node:test";
import assert from "node:assert/strict";

import {
  isValidText,
  byteLength,
} from "../scripts/game/text/rules.js";
import {
  prepareCustomText,
  prepareText,
  normalizeText,
  normalizeCustomText,
} from "../scripts/game/text/format.js";
import {
  prepareWordList,
  prepareWordListBytes,
  splitWords,
} from "../scripts/game/words/word-bank.js";
import { WordGenerator } from "../scripts/game/words/word-generator.js";
import { GameState } from "../scripts/state/game-state.js";
import {
  digitsForLineCount,
  findCursorLine,
  splitCodeLines,
} from "../scripts/game/code/lines.js";
import {
  codeHorizontalOffset,
  codeViewport,
} from "../scripts/game/code/window.js";
import {
  createCodeProgressStore,
  hashText,
} from "../scripts/state/code-progress.js";
import { createCodeLibrary } from "../scripts/state/code-library.js";
import { createWordBankLibrary } from "../scripts/game/words/library/store.js";
import { buildTokens } from "../scripts/ui/focus-view/lane-model.js";
import {
  DEFAULT_THEME,
  THEMES,
  isThemeId,
  themeName,
} from "../scripts/theme/themes.js";
import {
  applyTheme,
  createThemeStore,
} from "../scripts/theme/theme-store.js";

test("text rules reject controls and validate UTF-8 sizes", () => {
  assert.equal(isValidText("hello\n\tworld"), true);
  assert.equal(isValidText("caf\u00e9 \u21b5"), true);
  assert.equal(isValidText("bad\0byte"), false);
  assert.equal(isValidText("bad\x7fbyte"), false);
  assert.equal(byteLength("caf\u00e9"), 5);
});

test("code text normalizer expands tabs, trims, and keeps inner blanks", () => {
  const raw = "\n\tint x = 1;  \r\n\r\n\treturn x;\n";
  assert.equal(normalizeText(raw), "    int x = 1;\n\n    return x;");
  const prepared = prepareText(raw, "source file");
  assert.equal(prepared.ok, true);
  assert.equal(prepared.text, "    int x = 1;\n\n    return x;");
  assert.equal(prepareText("  \n\t", "source file").ok, false);
  assert.equal(prepareText("a\0b", "source file").ok, false);
  assert.equal(
    prepareText("a".repeat(4001), "source file").ok,
    false,
  );
});

test("custom text normalizer collapses spaces and preserves lines", () => {
  assert.equal(
    normalizeCustomText("  Hello   world  \n\n\tSecond\tline  \n"),
    "Hello world\n\nSecond line",
  );
  const poem = prepareCustomText(
    "Caf\u00e9, one more!\n\nA short poem?",
  );
  assert.equal(poem.ok, true);
  assert.equal(poem.text, "Caf\u00e9, one more!\n\nA short poem?");
  assert.equal(prepareCustomText(" \n\t").ok, false);
  assert.equal(prepareCustomText("bad\u0001").ok, false);
});

test("word bank parser splits separators and validates files", () => {
  assert.deepEqual(splitWords("alpha beta\n gamma,delta\t\r\n"), [
    "alpha",
    "beta",
    "gamma",
    "delta",
  ]);
  const prepared = prepareWordList("apple, banana\ncherry");
  assert.equal(prepared.ok, true);
  assert.deepEqual(prepared.words, ["apple", "banana", "cherry"]);
  assert.equal(prepareWordList(" , \n").ok, false);
  assert.equal(prepareWordListBytes(new TextEncoder().encode("ok, yes")).ok, true);
  assert.equal(prepareWordListBytes(new Uint8Array([0xff])).ok, false);
  assert.equal(prepareWordListBytes(new TextEncoder().encode("ok\0bad")).ok, false);
  assert.equal(prepareWordList("a".repeat(20001)).ok, false);
});

test("word generator uses custom word bank", () => {
  const words = ["alpha", "beta", "gamma"];
  const first = new WordGenerator({ seed: 7, customWords: words });
  const second = new WordGenerator({ seed: 7, customWords: words });
  for (let i = 0; i < 30; i += 1) {
    const word = first.nextWord();
    assert.ok(words.includes(word));
    assert.equal(word, second.nextWord());
  }
});

test("code game enter newline auto-fills next-line indentation", () => {
  const source = "if (x) {\n    y();\n    z();\n}";
  const game = new GameState({ mode: "code", sourceText: source, codeName: "a.js" });
  assert.equal(game.isCode(), true);
  assert.equal(game.totalChars(), Array.from(source).length);
  for (const ch of "if (x) {") game.typeChar(ch, 1000);
  const before = game.typed.length;
  game.enterNewline(1000);
  assert.equal(game.typed.length, before + 5);
  assert.equal(game.text[game.typed.length], "y");
  assert.equal(game.mistakes, 0);
  game.typeChar("z", 1000);
  assert.equal(game.mistakes, 1);
});

test("custom text game types newlines and UTF-8 codepoints", () => {
  const source = "Hi,\nthere!";
  const game = new GameState({ mode: "custom", sourceText: source });
  assert.equal(game.isCustom(), true);
  for (const ch of Array.from(source)) {
    game.typeChar(ch === "\n" ? "\n" : ch, 1000);
  }
  assert.equal(game.finished, true);
  assert.equal(game.keys, Array.from(source).length);
  assert.equal(game.mistakes, 0);
  assert.equal(game.correctChars(), Array.from(source).length);

  const uni = new GameState({ mode: "custom", sourceText: "caf\u00e9" });
  uni.typeChar("c", 1000);
  uni.typeChar("a", 1000);
  uni.typeChar("f", 1000);
  uni.typeChar("\u00e9", 1000);
  assert.equal(uni.finished, true);
  assert.equal(uni.mistakes, 0);
});

test("code restore progress keeps prefix and measures session typing", () => {
  const game = new GameState({ mode: "code", sourceText: "ab\ncd", codeName: "a.js" });
  game.restoreProgress(3);
  assert.equal(game.typed.length, 3);
  assert.equal(game.started, false);
  assert.equal(game.keys, 0);
  assert.equal(game.correctChars(), 0);
  game.typeChar("c", 1000);
  assert.equal(game.keys, 1);
  assert.equal(game.correctChars(), 1);
  game.typeChar("d", 1000);
  assert.equal(game.finished, true);
});

test("code line indexing and viewport math", () => {
  const chars = Array.from("a\nbb\n");
  const lines = splitCodeLines(chars);
  assert.equal(lines.length, 2);
  assert.deepEqual(lines[0], { start: 0, end: 1 });
  assert.equal(findCursorLine(lines, 1), 0);
  assert.equal(findCursorLine(lines, 2), 1);
  assert.equal(digitsForLineCount(99), 2);
  assert.equal(digitsForLineCount(100), 3);

  const viewport = codeViewport(40, 20, 10);
  assert.equal(viewport.visibleLines, 10);
  assert.equal(viewport.startLine, 15);
  assert.equal(codeViewport(40, 39, 10).startLine, 30);

  assert.equal(codeHorizontalOffset(30, 4, 10), 0);
  assert.equal(codeHorizontalOffset(30, 10, 10), 1);
  assert.equal(codeHorizontalOffset(30, 30, 10), 20);
});

test("code progress store saves, restores, and rejects stale state", () => {
  const map = new Map();
  const storage = {
    getItem: (key) => (map.has(key) ? map.get(key) : null),
    setItem: (key, value) => map.set(key, value),
    removeItem: (key) => map.delete(key),
  };
  const store = createCodeProgressStore(storage);
  const name = "demo.cpp";
  const text = "int main() {}";
  assert.equal(store.load(name, text), null);
  assert.equal(store.save(name, text, 5), true);
  assert.equal(store.load(name, text), 5);
  assert.equal(store.load(name, text + " "), null);
  store.clear(name, text);
  assert.equal(store.load(name, text), null);
  assert.equal(hashText("same"), hashText("same"));
  assert.notEqual(hashText("a"), hashText("b"));
  // Missing storage must be a safe no-op in private browsing.
  const weak = createCodeProgressStore(null);
  assert.equal(weak.load(name, text), null);
  assert.equal(weak.save(name, text, 2), false);
});

test("lane model supports newlines and UTF-8 words", () => {
  const tokens = buildTokens("caf\u00e9\n\nna\u00efve two");
  assert.equal(tokens.length, 3);
  assert.equal(tokens[0].text, "caf\u00e9");
  assert.equal(tokens[0].start, 0);
  assert.equal(tokens[0].end, 4);
  assert.equal(tokens[1].text, "na\u00efve");
  assert.equal(tokens[2].text, "two");
});

test("word bank library keeps saved banks bounded and deduped", () => {
  const map = new Map();
  const storage = {
    getItem: (key) => (map.has(key) ? map.get(key) : null),
    setItem: (key, value) => map.set(key, value),
  };
  const library = createWordBankLibrary(storage);
  assert.deepEqual(library.list(), []);
  assert.equal(library.add("", ["one"]), false);
  assert.equal(library.add("empty", []), false);
  assert.equal(library.add("first", ["alpha", "beta"]), true);
  assert.equal(library.add("second", ["gamma"]), true);
  assert.equal(library.add("first", ["alpha", "beta"]), true);
  assert.deepEqual(
    library.list().map((entry) => entry.name),
    ["first", "second"],
  );
  assert.deepEqual(library.list()[0].words, ["alpha", "beta"]);
  library.remove("second", ["gamma"]);
  assert.deepEqual(
    library.list().map((entry) => entry.name),
    ["first"],
  );
  for (let i = 0; i < 12; i += 1) {
    library.add(`bank${i}`, [`word${i}`]);
  }
  assert.equal(library.list().length, 8);
  assert.equal(library.list()[0].name, "bank11");

  const broken = {
    getItem: () => {
      throw new Error("storage disabled");
    },
    setItem: () => {
      throw new Error("storage disabled");
    },
  };
  const fallback = createWordBankLibrary(broken);
  assert.deepEqual(fallback.list(), []);
  assert.equal(fallback.add("bank", ["word"]), false);
  assert.deepEqual(createWordBankLibrary(null).list(), []);
});

test("theme catalog exposes ten unique themes", () => {
  assert.equal(THEMES.length, 10);
  assert.equal(new Set(THEMES.map((theme) => theme.id)).size, 10);
  assert.equal(isThemeId(DEFAULT_THEME), true);
  assert.equal(isThemeId("unknown"), false);
  assert.equal(themeName("midnight"), "Midnight");
  assert.equal(themeName("unknown"), "Ember");
});

test("code library keeps recent sources deduped and bounded", () => {
  const map = new Map();
  const storage = {
    getItem: (key) => (map.has(key) ? map.get(key) : null),
    setItem: (key, value) => map.set(key, value),
  };
  const library = createCodeLibrary(storage);
  assert.deepEqual(library.list(), []);
  assert.equal(library.add("", "x"), false);
  assert.equal(library.add("a.js", "one"), true);
  assert.equal(library.add("b.js", "two"), true);
  assert.equal(library.add("a.js", "one"), true);
  assert.deepEqual(
    library.list().map((entry) => entry.name),
    ["a.js", "b.js"],
  );
  library.remove("b.js", "two");
  assert.deepEqual(
    library.list().map((entry) => entry.name),
    ["a.js"],
  );
  for (let i = 0; i < 12; i += 1) {
    library.add(`file${i}.js`, `source ${i}`);
  }
  assert.equal(library.list().length, 8);
  assert.equal(library.list()[0].name, "file11.js");

  const broken = {
    getItem: () => {
      throw new Error("storage disabled");
    },
    setItem: () => {
      throw new Error("storage disabled");
    },
  };
  const fallback = createCodeLibrary(broken);
  assert.deepEqual(fallback.list(), []);
  assert.equal(fallback.add("a.js", "one"), false);
  assert.deepEqual(createCodeLibrary(null).list(), []);
});

test("theme store persists valid choices and falls back safely", () => {
  const map = new Map();
  const storage = {
    getItem: (key) => (map.has(key) ? map.get(key) : null),
    setItem: (key, value) => map.set(key, value),
  };
  const store = createThemeStore(storage);
  assert.equal(store.load(), "ember");
  assert.equal(store.save("ocean"), true);
  assert.equal(store.load(), "ocean");
  assert.equal(store.save("bogus"), false);
  assert.equal(store.load(), "ocean");

  const root = { dataset: {} };
  assert.equal(applyTheme("paper", root), "paper");
  assert.equal(root.dataset.theme, "paper");
  assert.equal(applyTheme("bogus", root), "ember");
  assert.equal(root.dataset.theme, "ember");

  const failing = {
    getItem: () => {
      throw new Error("storage disabled");
    },
    setItem: () => {
      throw new Error("storage disabled");
    },
  };
  const fallback = createThemeStore(failing);
  assert.equal(fallback.load(), "ember");
  assert.equal(fallback.save("violet"), false);
  assert.equal(createThemeStore(null).load(), "ember");
});


