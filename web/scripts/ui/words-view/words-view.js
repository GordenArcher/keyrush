// Owns the word DOM, caret placement, and 3-line viewport scrolling. Keeping
// measurement and caret math here means the game loop only deals with state.
export class WordsView {
  constructor({ viewport, words, caret }) {
    this.viewportEl = viewport;
    this.wordsEl = words;
    this.caretEl = caret;
    this.text = "";
    this.typed = [];
    this.wordEls = [];
    this.wordRanges = [];
    this.letterEls = [];
  }

  // Rebuilds word spans only when the text changes (new test or timed
  // extension). Reusing matching text avoids wiping DOM on every keypress.
  setText(text) {
    if (text === this.text) return;
    this.text = text;
    this.build();
  }

  build() {
    this.wordsEl.replaceChildren();
    // Disable transitions while resetting layout so a timed-mode text extension
    // does not animate the viewport back from the top before snapping to the
    // current line. update restores the stylesheet transition after positioning.
    this.wordsEl.style.transition = "none";
    this.wordsEl.style.transform = "translateY(0)";
    this.caretEl.style.transition = "none";
    this.wordEls = [];
    this.wordRanges = [];
    // Sparse array indexed by character index in text; separator spaces stay
    // undefined because they have no glyph node to colour.
    this.letterEls = new Array(this.text.length);
    const tokens = this.text.split(" ");
    let index = 0;

    tokens.forEach((token, tokenIndex) => {
      const wordEl = document.createElement("span");
      wordEl.className = "word";
      const start = index;
      for (let offset = 0; offset < token.length; offset += 1) {
        const letterEl = document.createElement("span");
        letterEl.className = "letter";
        letterEl.textContent = token[offset];
        wordEl.appendChild(letterEl);
        this.letterEls[index] = letterEl;
        index += 1;
      }
      this.wordEls.push(wordEl);
      this.wordRanges.push({ start, end: index });
      this.wordsEl.appendChild(wordEl);
      // Reserve the separator's index so typed positions stay aligned with
      // the joined text string.
      if (tokenIndex < tokens.length - 1) index += 1;
    });
  }

  // Applies typed character states and current-word focus. Called on every key
  // and after resize so caret and scroll positions stay accurate.
  update(typed) {
    this.typed = typed;
    const cursor = typed.length;

    for (let i = 0; i < this.text.length; i += 1) {
      const letterEl = this.letterEls[i];
      if (!letterEl) continue;
      const expected = this.text[i];
      if (i < cursor) {
        const ok = typed[i] === expected;
        // Wrong glyphs display what the player actually hit, matching the
        // terminal feedback rather than only marking the target cell red.
        letterEl.textContent = ok ? expected : typed[i];
        letterEl.classList.toggle("correct", ok);
        letterEl.classList.toggle("incorrect", !ok);
      } else {
        letterEl.textContent = expected;
        letterEl.classList.remove("correct", "incorrect");
      }
    }

    const activeWord = this.findActiveWord(cursor);
    this.wordEls.forEach((wordEl, wordIndex) => {
      wordEl.classList.toggle("active", wordIndex === activeWord);
    });

    const { startLine, stride } = this.scrollToLine(activeWord);
    // Restore transitions only after the rebuild snap position is committed.
    this.wordsEl.style.transition = "";
    this.updateCaret(cursor, startLine, stride);
  }

  // Active word is the last word whose start index is at or before the cursor.
  // That keeps the space after a word belonging to the word just completed.
  findActiveWord(cursor) {
    let active = 0;
    for (let i = 0; i < this.wordRanges.length; i += 1) {
      if (this.wordRanges[i].start <= cursor) active = i;
    }
    return active;
  }

  // Keeps the active line within the 3 visible rows. Once typing moves past
  // the third line, the block slides up so the active line stays at bottom.
  scrollToLine(activeWord) {
    const activeEl = this.wordEls[activeWord];
    if (!activeEl) return { startLine: 0, stride: 1 };
    const stride = this.wordEls[0].offsetHeight || 1;
    const line = Math.round(activeEl.offsetTop / stride);
    const startLine = Math.max(0, line - 2);
    this.wordsEl.style.transform = `translateY(${-startLine * stride}px)`;
    return { startLine, stride };
  }

  // Caret is placed from layout-relative rects rather than the animated
  // transformed position, otherwise a line scroll could leave it stranded
  // below the clipped viewport for a frame.
  updateCaret(cursor, startLine, stride) {
    if (this.text.length === 0) {
      this.caretEl.classList.remove("visible");
      return;
    }
    const wordsRect = this.wordsEl.getBoundingClientRect();
    const viewportRect = this.viewportEl.getBoundingClientRect();
    const fontSize = parseFloat(getComputedStyle(this.wordsEl).fontSize);

    let anchorEl = this.letterEls[Math.min(cursor, this.text.length - 1)];
    let anchorX = null;
    const cursorAtEnd = cursor >= this.text.length;

    if (!cursorAtEnd && this.text[cursor] === " ") {
      // Separator cells have no DOM node; anchor to the right edge of the
      // previous glyph so the caret sits on the word boundary space.
      let prev = cursor - 1;
      while (prev >= 0 && !this.letterEls[prev]) prev -= 1;
      anchorEl = this.letterEls[prev];
      if (anchorEl) {
        const rect = anchorEl.getBoundingClientRect();
        anchorX = rect.right - viewportRect.left;
      }
    }

    if (!anchorEl) {
      this.caretEl.classList.remove("visible");
      return;
    }

    const anchorRect = anchorEl.getBoundingClientRect();
    const x =
      anchorX !== null
        ? anchorX
        : (cursorAtEnd ? anchorRect.right : anchorRect.left) - viewportRect.left;
    // Subtract the target scroll offset explicitly so transition timing does
    // not affect the destination; the CSS transition animates the movement.
    const layoutTop = anchorRect.top - wordsRect.top;
    const y = layoutTop - startLine * stride + (stride - fontSize) / 2;

    this.caretEl.style.transform = `translate(${x}px, ${y}px)`;
    this.caretEl.style.height = `${fontSize}px`;
    this.caretEl.style.transition = "";
    this.caretEl.classList.add("visible");
  }

  // Re-layout after a window resize because wrapping and line offsets change
  // while the game state stays untouched.
  relayout() {
    this.update(this.typed);
  }
}
