import {
  MAX_WORD_LIST_BYTES,
  byteLength,
  decodeUtf8Bytes,
  isValidText,
} from "../text/rules.js";

// Word-bank files can be one-per-line, comma lists, or space separated; all
// ASCII separators are treated the same, and UTF-8 continuation bytes never
// collide with them.
export const isWordSeparator = (ch) =>
  ch === " " || ch === "\t" || ch === "\n" || ch === "\r" || ch === ",";

export const splitWords = (text) => {
  const words = [];
  let current = "";
  for (const ch of text) {
    if (isWordSeparator(ch)) {
      if (current.length > 0) {
        words.push(current);
        current = "";
      }
      continue;
    }
    current += ch;
  }
  if (current.length > 0) words.push(current);
  return words;
};

export const prepareWordList = (raw) => {
  if (!isValidText(raw)) {
    return {
      ok: false,
      error: "word list must be text (binary or invalid UTF-8 byte found)",
    };
  }
  if (byteLength(raw) > MAX_WORD_LIST_BYTES) {
    return {
      ok: false,
      error: `word list is too large (max ${MAX_WORD_LIST_BYTES} bytes)`,
    };
  }
  const words = splitWords(raw);
  if (words.length === 0) {
    return { ok: false, error: "word list has no words" };
  }
  return { ok: true, words };
};

export const prepareWordListBytes = (bytes) => {
  const decoded = decodeUtf8Bytes(bytes);
  if (!decoded.ok) {
    return {
      ok: false,
      error: "word list file must be text (binary or invalid UTF-8 byte found)",
    };
  }
  const prepared = prepareWordList(decoded.text);
  if (!prepared.ok) {
    return {
      ok: false,
      error: `word list file ${prepared.error.replace(/^word list /, "")}`,
    };
  }
  return prepared;
};
