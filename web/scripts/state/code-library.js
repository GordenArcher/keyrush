const STORAGE_KEY = "keyrush.code.library.v1";
const MAX_RECENT_ENTRIES = 8;

// Recent code sources live beside the cursor saves so pasted snippets and
// opened files can be resumed without pasting or picking the file again.
// Storage is bounded because each entry keeps the full normalized source.
export const createCodeLibrary = (storage) => {
  const read = () => {
    if (!storage) return [];
    try {
      const raw = storage.getItem(STORAGE_KEY);
      if (!raw) return [];
      const parsed = JSON.parse(raw);
      if (!Array.isArray(parsed)) return [];
      return parsed
        .filter(
          (entry) =>
            entry &&
            typeof entry.name === "string" &&
            entry.name.length > 0 &&
            typeof entry.text === "string" &&
            entry.text.length > 0 &&
            typeof entry.savedAt === "number",
        )
        .slice(0, MAX_RECENT_ENTRIES);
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

  return {
    list: () => read(),
    add: (name, text) => {
      if (!name || !text) return false;
      // Same source is moved to the top instead of duplicated; an edited file
      // with the same name keeps its own history row because content differs.
      const entries = read().filter(
        (entry) => !(entry.name === name && entry.text === text),
      );
      entries.unshift({ name, text, savedAt: Date.now() });
      return write(entries.slice(0, MAX_RECENT_ENTRIES));
    },
    remove: (name, text) =>
      write(
        read().filter(
          (entry) => !(entry.name === name && entry.text === text),
        ),
      ),
  };
};
