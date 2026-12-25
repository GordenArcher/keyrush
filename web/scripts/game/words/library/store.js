const STORAGE_KEY = "keyrush.word-banks.v1";
const MAX_SAVED_BANKS = 8;

const isStoredBank = (entry) =>
  entry &&
  typeof entry.name === "string" &&
  entry.name.length > 0 &&
  Array.isArray(entry.words) &&
  entry.words.length > 0 &&
  entry.words.every((word) => typeof word === "string" && word.length > 0) &&
  typeof entry.savedAt === "number";

const sameWords = (left, right) =>
  left.length === right.length &&
  left.every((word, index) => word === right[index]);

// Word banks survive reloads in localStorage so custom lists can be chosen
// again from the composer instead of retyping or re-uploading them. Reads
// filter malformed entries and writes stay best-effort in private browsing.
export const createWordBankLibrary = (storage) => {
  const read = () => {
    if (!storage) return [];
    try {
      const raw = storage.getItem(STORAGE_KEY);
      if (!raw) return [];
      const parsed = JSON.parse(raw);
      if (!Array.isArray(parsed)) return [];
      return parsed.filter(isStoredBank).slice(0, MAX_SAVED_BANKS);
    } catch {
      return [];
    }
  };

  const write = (entries) => {
    if (!storage) return false;
    try {
      storage.setItem(STORAGE_KEY, JSON.stringify(entries));
      return true;
    } catch {
      return false;
    }
  };

  const matches = (entry, name, words) =>
    entry.name === name && sameWords(entry.words, words);

  return {
    list: () => read(),
    add: (name, words) => {
      if (!name || !Array.isArray(words) || words.length === 0) return false;
      const entries = read().filter((entry) => !matches(entry, name, words));
      entries.unshift({ name, words: [...words], savedAt: Date.now() });
      return write(entries.slice(0, MAX_SAVED_BANKS));
    },
    remove: (name, words) =>
      write(read().filter((entry) => !matches(entry, name, words))),
  };
};
