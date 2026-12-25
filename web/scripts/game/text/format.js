import {
  MAX_TEXT_BYTES,
  TAB_WIDTH,
  byteLength,
  isValidText,
} from "./rules.js";

// Expands tabs on 4-column tab stops, trims per-line trailing spaces, drops
// outer blank lines, and removes the trailing newline. Internal blank lines
// survive because source files and prose use them for rhythm.
export const normalizeText = (raw) => {
  const lines = [];
  let current = "";
  let column = 0;
  const finishLine = () => {
    while (current.endsWith(" ")) current = current.slice(0, -1);
    lines.push(current);
    current = "";
    column = 0;
  };

  const chars = Array.from(raw);
  for (let i = 0; i < chars.length; i += 1) {
    const ch = chars[i];
    if (ch === "\r") {
      if (chars[i + 1] === "\n") continue;
      finishLine();
      continue;
    }
    if (ch === "\n") {
      finishLine();
      continue;
    }
    if (ch === "\t") {
      const spaces = TAB_WIDTH - (column % TAB_WIDTH);
      current += " ".repeat(spaces);
      column += spaces;
      continue;
    }
    current += ch;
    column += 1;
  }
  if (current.length > 0 || lines.length === 0) finishLine();

  let first = 0;
  while (first < lines.length && lines[first].length === 0) first += 1;
  let last = lines.length;
  while (last > first && lines[last - 1].length === 0) last -= 1;
  return lines.slice(first, last).join("\n");
};

// Shared validate -> normalize -> size check for code files and text pastes.
export const prepareText = (raw, label) => {
  if (!isValidText(raw)) {
    return {
      ok: false,
      error: `${label} must be text (binary or invalid UTF-8 byte found)`,
    };
  }
  const text = normalizeText(raw);
  if (text.length === 0) {
    return { ok: false, error: `${label} has no typable text` };
  }
  if (byteLength(text) > MAX_TEXT_BYTES) {
    return {
      ok: false,
      error: `${label} is too large (max ${MAX_TEXT_BYTES} bytes after formatting)`,
    };
  }
  return { ok: true, text };
};

// Custom prose/poem mode runs in the word lane, so space runs collapse and
// each line is trimmed, while line breaks and internal blank lines survive.
export const normalizeCustomText = (raw) => {
  const lines = [];
  const chars = Array.from(raw);
  let current = "";
  let pendingSpace = false;
  const finishLine = () => {
    while (current.endsWith(" ")) current = current.slice(0, -1);
    lines.push(current);
    current = "";
    pendingSpace = false;
  };

  for (let i = 0; i < chars.length; i += 1) {
    const ch = chars[i];
    if (ch === "\r") {
      if (chars[i + 1] === "\n") continue;
      finishLine();
      continue;
    }
    if (ch === "\n") {
      finishLine();
      continue;
    }
    if (ch === " " || ch === "\t") {
      if (current.length > 0) pendingSpace = true;
      continue;
    }
    if (pendingSpace) {
      current += " ";
      pendingSpace = false;
    }
    current += ch;
  }
  if (current.length > 0 || lines.length === 0) finishLine();

  let first = 0;
  while (first < lines.length && lines[first].length === 0) first += 1;
  let last = lines.length;
  while (last > first && lines[last - 1].length === 0) last -= 1;
  return lines.slice(first, last).join("\n");
};

export const prepareCustomText = (raw) => {
  if (!isValidText(raw)) {
    return {
      ok: false,
      error: "custom text must be text (binary or invalid UTF-8 byte found)",
    };
  }
  const text = normalizeCustomText(raw);
  if (text.length === 0) {
    return { ok: false, error: "custom text has no typable text" };
  }
  if (byteLength(text) > MAX_TEXT_BYTES) {
    return {
      ok: false,
      error: `custom text is too large (max ${MAX_TEXT_BYTES} bytes after formatting)`,
    };
  }
  return { ok: true, text };
};
