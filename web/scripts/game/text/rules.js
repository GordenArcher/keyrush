// Shared limits and validation rules mirroring the terminal's TextFormat.
// Kept in one place so code mode, custom text, and word-bank files all reject
// binary/control input and oversized payloads the same way.
export const TAB_WIDTH = 4;
export const MAX_TEXT_BYTES = 4000;
export const MAX_WORD_LIST_BYTES = 20000;

const encoder = new TextEncoder();
const decoder = new TextDecoder("utf-8", { fatal: true });

export const byteLength = (text) => encoder.encode(text).length;

// JS strings are already decoded; reject C0/DEL controls (except newline, tab,
// carriage return) and lone surrogates, while allowing valid Unicode symbols.
export const isValidText = (text) => {
  for (const ch of text) {
    const code = ch.codePointAt(0);
    if (code === 10 || code === 9 || code === 13) continue;
    if (code >= 0x20 && code <= 0x7e) continue;
    if (code >= 0xd800 && code <= 0xdfff) return false;
    if (code < 0x20 || code === 0x7f) return false;
  }
  return true;
};

// Fatal UTF-8 decode lets browser File.arrayBuffer uploads reject binary or
// malformed input before the formatter ever sees it.
export const decodeUtf8Bytes = (bytes) => {
  try {
    return { ok: true, text: decoder.decode(bytes) };
  } catch {
    return {
      ok: false,
      error: "must be text (binary or invalid UTF-8 byte found)",
    };
  }
};
