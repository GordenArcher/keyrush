// Stable FNV-1a hash over UTF-16 code units; only used to key and validate
// saved code sessions in localStorage across reloads, not for security.
export const hashText = (text) => {
  let hash = 0x811c9dc5;
  for (let i = 0; i < text.length; i += 1) {
    hash ^= text.charCodeAt(i);
    hash = Math.imul(hash, 0x01000193) >>> 0;
  }
  return hash.toString(16).padStart(8, "0");
};

// localStorage can be unavailable (privacy mode, tests); every operation is
// best-effort and must never break typing.
export const createCodeProgressStore = (storage) => ({
  load: (name, text) => {
    if (!storage) return null;
    try {
      const raw = storage.getItem(`keyrush.code.${hashText(name)}.${hashText(text)}`);
      if (!raw) return null;
      const parsed = JSON.parse(raw);
      if (
        !parsed ||
        parsed.hash !== hashText(text) ||
        !Number.isInteger(parsed.cursor) ||
        parsed.cursor <= 0
      ) {
        return null;
      }
      return parsed.cursor;
    } catch {
      return null;
    }
  },
  save: (name, text, cursor) => {
    if (!storage) return false;
    try {
      storage.setItem(
        `keyrush.code.${hashText(name)}.${hashText(text)}`,
        JSON.stringify({ hash: hashText(text), cursor }),
      );
      return true;
    } catch {
      return false;
    }
  },
  clear: (name, text) => {
    if (!storage) return;
    try {
      storage.removeItem(`keyrush.code.${hashText(name)}.${hashText(text)}`);
    } catch {
      // Ignore storage failures while clearing a finished session.
    }
  },
});
