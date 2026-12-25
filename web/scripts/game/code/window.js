// Vertical code viewport keeps the active line near the middle so upcoming
// source gives context while long files scroll one screen at a time.
export const codeViewport = (totalLines, cursorLine, maxVisible) => {
  const total = Math.max(1, totalLines);
  const visible = Math.max(1, Math.min(total, Math.max(1, maxVisible)));
  const maxStart = Math.max(0, total - visible);
  const desired = cursorLine - Math.floor(visible / 2);
  const startLine = Math.max(0, Math.min(maxStart, desired));
  return { startLine, visibleLines: visible };
};

// Horizontal character offset for a long physical line instead of soft
// wrapping. A cursor equal to line length means the trailing newline marker;
// scroll to the line end so that marker stays visible.
export const codeHorizontalOffset = (lineLength, cursorColumn, capacity) => {
  const safeCapacity = Math.max(1, capacity);
  if (lineLength <= safeCapacity) return 0;
  const maxOffset = lineLength - safeCapacity;
  if (cursorColumn >= lineLength) return maxOffset;
  const desired =
    cursorColumn >= safeCapacity ? cursorColumn - safeCapacity + 1 : 0;
  return Math.min(desired, maxOffset);
};
