// Line range over the codepoint array, excluding the terminating newline.
// Indexing characters rather than UTF-16 units keeps cursor positions aligned
// with GameState typed entries for multi-byte source symbols.
export const splitCodeLines = (chars) => {
  const lines = [];
  if (chars.length === 0) return lines;
  let start = 0;
  while (start < chars.length) {
    let end = start;
    while (end < chars.length && chars[end] !== "\n") end += 1;
    lines.push({ start, end });
    if (end === chars.length) break;
    start = end + 1;
    // Normalized sources have no trailing newline, but do not invent a phantom
    // blank final line if a raw string ends with one.
    if (start === chars.length) break;
  }
  return lines;
};

export const findCursorLine = (lines, cursor) => {
  if (lines.length === 0) return 0;
  let active = 0;
  for (let i = 0; i < lines.length; i += 1) {
    if (lines[i].start <= cursor) active = i;
  }
  return active;
};

export const digitsForLineCount = (lineCount) => {
  let digits = 1;
  let value = Math.max(1, lineCount);
  while (value >= 10) {
    digits += 1;
    value = Math.floor(value / 10);
  }
  return digits;
};
