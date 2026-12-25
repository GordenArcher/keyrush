import { buildTokens, findActiveTokenIndex } from "./lane-model.js";

const MODE_WORDS = "words";
const MODE_CUSTOM = "custom";
const COMPACT_PIPS_THRESHOLD = 40;
const NEWLINE_MARKER = "\u21b5";

// Renders the Spotlight Lane: one large active word, the next word as a left
// ghost preview, progress pips for word/custom runs, and the moving caret.
// Keeping DOM measurement here lets the game loop stay purely state-driven.
export class FocusView {
  constructor({ activeWord, activeLetters, ghost, ghostWord, caret, pips }) {
    this.activeWordEl = activeWord;
    this.activeLettersEl = activeLetters;
    this.ghostEl = ghost;
    this.ghostWordEl = ghostWord;
    this.caretEl = caret;
    this.pipsEl = pips;
    this.text = "";
    this.mode = MODE_WORDS;
    this.chars = [];
    this.tokens = [];
    this.typed = [];
    this.activeIndex = null;
    this.activeToken = null;
    this.activeChars = [];
    this.letterEls = [];
    this.newlineMarkerEl = null;
    this.pipEls = [];
  }

  // Clears per-test DOM and cached indices before a fresh run. Doing this
  // separately stops the first word of a retry from animating backward based
  // on the previous run's last active index.
  reset() {
    this.text = "";
    this.mode = MODE_WORDS;
    this.chars = [];
    this.tokens = [];
    this.typed = [];
    this.activeIndex = null;
    this.activeToken = null;
    this.activeChars = [];
    this.letterEls = [];
    this.newlineMarkerEl = null;
    this.activeLettersEl.replaceChildren();
    this.activeWordEl.classList.remove("enter-forward", "enter-backward");
    this.ghostWordEl.textContent = "";
    this.ghostEl.classList.add("empty");
    this.clearPips();
    this.caretEl.classList.remove("visible");
  }

  // Applies new text or typed input. Active word DOM only rebuilds when the
  // token itself changes, so letter colour updates stay cheap during typing.
  update(text, typed, mode) {
    this.typed = typed;
    this.mode = mode;
    const textChanged = text !== this.text;
    if (textChanged) {
      this.text = text;
      this.chars = Array.from(text);
      this.tokens = buildTokens(text);
    }

    const cursor = typed.length;
    const nextIndex = findActiveTokenIndex(this.tokens, cursor);
    const nextToken = nextIndex >= 0 ? this.tokens[nextIndex] : null;
    const previousIndex = this.activeIndex;
    const previousToken = this.activeToken;
    const tokenChanged =
      !previousToken ||
      !nextToken ||
      previousToken.start !== nextToken.start ||
      previousToken.text !== nextToken.text;

    this.activeIndex = nextIndex;
    this.activeToken = nextToken;

    if (tokenChanged) {
      // Moving forward means the separator advanced past a word; backspace
      // moves focus back to the previous token.
      const direction =
        previousIndex !== null && nextIndex < previousIndex ? "backward" : "forward";
      this.renderActiveWord(nextToken, direction);
      this.renderGhost();
      this.renderPips();
    } else if (textChanged) {
      // Timed mode extends the text buffer; the active token can stay the same
      // while the ghost preview and pip count need to catch up.
      this.renderGhost();
      this.renderPips();
    } else if (mode === MODE_WORDS || mode === MODE_CUSTOM) {
      this.updatePips();
    } else {
      this.clearPips();
    }

    this.updateLetters(cursor);
    this.updateCaret(cursor);
  }

  renderActiveWord(token, direction) {
    this.activeLettersEl.replaceChildren();
    this.letterEls = [];
    this.activeChars = [];
    this.newlineMarkerEl = null;
    this.activeWordEl.classList.remove("enter-forward", "enter-backward");
    if (!token) {
      this.caretEl.classList.remove("visible");
      return;
    }

    this.activeChars = Array.from(token.text);
    for (const char of this.activeChars) {
      const letterEl = document.createElement("span");
      letterEl.className = "letter";
      letterEl.textContent = char;
      this.activeLettersEl.appendChild(letterEl);
      this.letterEls.push(letterEl);
    }
    // Custom poems/sentences can put a newline right after this word; show a
    // visible Enter marker so the player knows the separator is ↵ not space.
    if (token.end < this.chars.length && this.chars[token.end] === "\n") {
      const marker = document.createElement("span");
      marker.className = "letter newline-marker";
      marker.textContent = NEWLINE_MARKER;
      this.activeLettersEl.appendChild(marker);
      this.newlineMarkerEl = marker;
    }

    // Forcing reflow restarts the same CSS animation class on repeated words
    // or retries where the direction did not change.
    void this.activeWordEl.offsetWidth;
    this.activeWordEl.classList.add(
      direction === "backward" ? "enter-backward" : "enter-forward",
    );
  }

  renderGhost() {
    const nextToken =
      this.activeIndex >= 0 ? this.tokens[this.activeIndex + 1] : undefined;
    const nextText = nextToken ? nextToken.text : "";
    this.ghostWordEl.textContent = nextText;
    this.ghostEl.classList.toggle("empty", !nextText);
  }

  // Rebuilds the pip ribbon only when the token count changes (new test or
  // mode switch) and otherwise just updates done/active classes. Timed/code
  // runs use the bottom progress bar instead of pips.
  renderPips() {
    if (this.mode !== MODE_WORDS && this.mode !== MODE_CUSTOM) {
      this.clearPips();
      return;
    }
    const count = this.tokens.length;
    if (this.pipEls.length !== count) {
      this.pipsEl.replaceChildren();
      this.pipEls = [];
      this.pipsEl.classList.toggle("compact", count > COMPACT_PIPS_THRESHOLD);
      for (let i = 0; i < count; i += 1) {
        const pip = document.createElement("span");
        pip.className = "pip";
        this.pipsEl.appendChild(pip);
        this.pipEls.push(pip);
      }
    }
    this.updatePips();
  }

  updatePips() {
    for (let i = 0; i < this.pipEls.length; i += 1) {
      const pip = this.pipEls[i];
      pip.classList.toggle("done", i < this.activeIndex);
      pip.classList.toggle("active", i === this.activeIndex);
    }
  }

  clearPips() {
    if (this.pipEls.length > 0 || this.pipsEl.childElementCount > 0) {
      this.pipsEl.replaceChildren();
      this.pipsEl.classList.remove("compact");
      this.pipEls = [];
    }
  }

  updateLetters(cursor) {
    const token = this.activeToken;
    if (!token) return;
    for (let i = 0; i < this.letterEls.length; i += 1) {
      const letterEl = this.letterEls[i];
      if (!letterEl) continue;
      const globalIndex = token.start + i;
      const expected = this.activeChars[i];
      if (globalIndex < cursor) {
        const ok = this.typed[globalIndex] === expected;
        // Keep the expected glyph visible and color it coral on a mistake;
        // replacing it with the typed glyph would hide the target character.
        letterEl.textContent = expected;
        letterEl.classList.toggle("correct", ok);
        letterEl.classList.toggle("incorrect", !ok);
      } else {
        letterEl.textContent = expected;
        letterEl.classList.remove("correct", "incorrect");
      }
    }
  }

  // Caret x is measured relative to the active word itself so it rides along
  // with the word-enter animation instead of needing per-frame repositioning.
  updateCaret(cursor) {
    const token = this.activeToken;
    const waitingOnNewline =
      cursor < this.chars.length && this.chars[cursor] === "\n";
    if (this.newlineMarkerEl) {
      this.newlineMarkerEl.classList.toggle("current", waitingOnNewline);
    }
    if (!token || this.letterEls.length === 0) {
      this.caretEl.classList.remove("visible");
      return;
    }
    if (waitingOnNewline && this.newlineMarkerEl) {
      // The newline marker itself is the caret target in that state.
      this.caretEl.classList.remove("visible");
      return;
    }

    const wordRect = this.activeWordEl.getBoundingClientRect();
    const fontSize = parseFloat(getComputedStyle(this.activeWordEl).fontSize);
    const localCursor = cursor - token.start;
    let x;

    if (localCursor < this.letterEls.length) {
      const letterRect =
        this.letterEls[Math.max(0, localCursor)].getBoundingClientRect();
      x = letterRect.left - wordRect.left;
    } else {
      // Cursor waits on the separator space; park the caret after the last glyph.
      const lastRect =
        this.letterEls[this.letterEls.length - 1].getBoundingClientRect();
      x = lastRect.right - wordRect.left;
    }

    const y = (wordRect.height - fontSize) / 2;
    this.caretEl.style.transform = `translate(${x}px, ${y}px)`;
    this.caretEl.style.height = `${fontSize}px`;
    this.caretEl.classList.add("visible");
  }

  // Re-measures after a resize because font clamp changes glyph widths.
  relayout() {
    if (this.text) this.update(this.text, this.typed, this.mode);
  }
}
