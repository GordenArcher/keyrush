import {
  digitsForLineCount,
  findCursorLine,
  splitCodeLines,
} from "../../game/code/lines.js";
import { codeViewport } from "../../game/code/window.js";

const MAX_VISIBLE_ROWS = 10;
const SMALL_SCREEN_VISIBLE_ROWS = 6;
const SMALL_SCREEN_HEIGHT = 640;
const SPACE_GLYPH = "\u00b7";
const NEWLINE_GLYPH = "\u21b5";

// Renders the web code viewport: one physical source line per row (no soft
// wrapping), numbered gutter, space dots, Enter markers, vertical viewport
// scrolling, and horizontal scrolling on long active lines.
export class CodeView {
  constructor({ linesEl }) {
    this.linesEl = linesEl;
    this.game = null;
  }

  reset() {
    this.linesEl.replaceChildren();
    this.game = null;
  }

  update(game) {
    this.game = game;
    const chars = Array.from(game.text);
    const lines = splitCodeLines(chars);
    const digits = digitsForLineCount(lines.length);
    this.linesEl.style.setProperty("--code-gutter", `${digits}ch`);
    const cursor = game.typed.length;
    const cursorLine = findCursorLine(lines, cursor);
    const innerHeight =
      typeof window === "undefined" ? 900 : window.innerHeight;
    const maxVisible =
      innerHeight < SMALL_SCREEN_HEIGHT
        ? SMALL_SCREEN_VISIBLE_ROWS
        : MAX_VISIBLE_ROWS;
    const viewport = codeViewport(lines.length, cursorLine, maxVisible);

    const fragment = document.createDocumentFragment();
    let activeSource = null;
    let activeCharsEl = null;
    let cursorSpan = null;

    for (let i = 0; i < viewport.visibleLines; i += 1) {
      const lineIndex = viewport.startLine + i;
      const line = lines[lineIndex];
      const active = lineIndex === cursorLine;

      const row = document.createElement("div");
      row.className = `code-line${active ? " active" : ""}`;

      const lineNo = document.createElement("span");
      lineNo.className = "line-no";
      lineNo.textContent = String(lineIndex + 1).padStart(digits, " ");

      const bar = document.createElement("span");
      bar.className = "line-bar";
      bar.textContent = "\u2502";

      const source = document.createElement("div");
      source.className = "code-source";
      const charsEl = document.createElement("span");
      charsEl.className = "code-chars";

      const appendChar = (index, glyph) => {
        const span = document.createElement("span");
        span.className = "code-char";
        span.textContent = glyph;
        if (index < cursor) {
          const ok = index < game.typed.length && game.typed[index] === chars[index];
          span.classList.add(ok ? "correct" : "incorrect");
        } else if (index === cursor) {
          span.classList.add("current");
          cursorSpan = span;
        }
        charsEl.appendChild(span);
      };

      for (let idx = line.start; idx < line.end; idx += 1) {
        const ch = chars[idx];
        appendChar(idx, ch === " " ? SPACE_GLYPH : ch);
      }
      const hasNewline = line.end < chars.length && chars[line.end] === "\n";
      if (hasNewline) appendChar(line.end, NEWLINE_GLYPH);

      source.appendChild(charsEl);
      row.append(lineNo, bar, source);
      fragment.appendChild(row);
      if (active) {
        activeSource = source;
        activeCharsEl = charsEl;
      }
    }

    this.linesEl.replaceChildren(fragment);

    // Keep the active cursor cell visible horizontally using pixel geometry;
    // inactive long lines simply clip at the source edge.
    if (activeSource && activeCharsEl && cursorSpan) {
      const sourceRect = activeSource.getBoundingClientRect();
      const cursorRect = cursorSpan.getBoundingClientRect();
      const overflowRight = cursorRect.right - sourceRect.right;
      if (overflowRight > 0) {
        activeCharsEl.style.transform = `translateX(${-overflowRight}px)`;
      }
    }
  }

  relayout() {
    if (this.game) this.update(this.game);
  }
}
