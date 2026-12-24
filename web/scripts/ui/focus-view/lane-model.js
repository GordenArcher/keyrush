// Splits generated text into token ranges once per text change so the focus
// view can map typed character indices to active/next words without rescanning
// the string on every keypress. Ranges are [start, end) into the joined text,
// where spaces occupy one index between tokens.
export const buildTokens = (text) => {
  const tokens = [];
  if (!text) return tokens;
  const parts = text.split(" ");
  let index = 0;
  parts.forEach((part, partIndex) => {
    const start = index;
    const end = start + part.length;
    tokens.push({ text: part, start, end });
    // Separator space takes one index after every token except the last.
    index = end + (partIndex < parts.length - 1 ? 1 : 0);
  });
  return tokens;
};

// Active token is the last one whose start index is at or before the cursor.
// That keeps the space after a finished word attached to that word until the
// space key actually advances the cursor to the next token.
export const findActiveTokenIndex = (tokens, cursor) => {
  if (tokens.length === 0) return -1;
  let active = 0;
  for (let i = 0; i < tokens.length; i += 1) {
    if (tokens[i].start <= cursor) active = i;
  }
  return active;
};
