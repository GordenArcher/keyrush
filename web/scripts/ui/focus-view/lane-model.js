// Splits text into word tokens over codepoints. Whitespace separators (space
// or newline) occupy character indices between tokens, matching the typed
// cursor positions for generated text and custom poems/prose alike.
const isSeparator = (ch) => ch === " " || ch === "\n";

export const buildTokens = (text) => {
  const chars = Array.from(text);
  const tokens = [];
  let i = 0;
  while (i < chars.length) {
    while (i < chars.length && isSeparator(chars[i])) i += 1;
    if (i >= chars.length) break;
    const start = i;
    while (i < chars.length && !isSeparator(chars[i])) i += 1;
    tokens.push({ text: chars.slice(start, i).join(""), start, end: i });
  }
  return tokens;
};

// Active token is the last one whose start index is at or before the cursor.
// That keeps the separator after a word attached to that word until the space
// or newline key moves the cursor to the next token.
export const findActiveTokenIndex = (tokens, cursor) => {
  if (tokens.length === 0) return -1;
  let active = 0;
  for (let i = 0; i < tokens.length; i += 1) {
    if (tokens[i].start <= cursor) active = i;
  }
  return active;
};
