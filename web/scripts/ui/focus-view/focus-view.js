import { buildTokens, findActiveTokenIndex } from "./lane-model.js";

const MODE_WORDS = "words";
const COMPACT_PIPS_THRESHOLD = 40;

// Renders the Spotlight Lane: one large active word, the next word as a left
// ghost preview, progress pips for word runs, and the moving caret. Keeping
// DOM measurement here lets the game loop stay purely state-driven.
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
    this.tokens = [];
    this.typed = [];
    this.activeIndex = null;
    this.activeToken = null;
    this.letterEls = [];
    this.pipEls = [];
  }

  // Clears per-test DOM and cached indices before a fresh run. Doing this
  // separately stops the first word of a retry from animating backward based
  // on the previous run's last active index.
  reset() {
    this.text = "";
    this.mode = MODE_WORDS;
    this.tokens = [];
    this.typed = [];
    this.activeIndex = null;
    this.activeToken = null;
    this.letterEls = [];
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
      // Moving forward means space advanced past a word; backspace moves back.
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
    } else if (mode === MODE_WORDS) {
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
    this.activeWordEl.classList.remove("enter-forward", "enter-backward");
    if (!token) {
      this.caretEl.classList.remove("visible");
      return;
    }

    for (const char of token.text) {
      const letterEl = document.createElement("span");
      letterEl.className = "letter";
      letterEl.textContent = char;
      this.activeLettersEl.appendChild(letterEl);
      this.letterEls.push(letterEl);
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
  // mode switch) and otherwise just updates done/active classes. Timed runs
  // replace pips with the countdown progress bar.
  renderPips() {
    if (this.mode !== MODE_WORDS) {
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
    for (let i = 0; i < token.text.length; i += 1) {
      const letterEl = this.letterEls[i];
      if (!letterEl) continue;
      const globalIndex = token.start + i;
      const expected = token.text[i];
      if (globalIndex < cursor) {
        const ok = this.typed[globalIndex] === expected;
        // Show the actual typed glyph on error so the wrong key is visible
        // immediately, matching terminal behaviour; backspace restores expected.
        letterEl.textContent = ok ? expected : this.typed[globalIndex];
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
    if (!token || this.letterEls.length === 0) {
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
