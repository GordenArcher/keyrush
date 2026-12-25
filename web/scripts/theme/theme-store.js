import { DEFAULT_THEME, isThemeId } from "./themes.js";

const STORAGE_KEY = "keyrush.theme";

// localStorage can be unavailable in private browsing or tests, so reads and
// writes fall back to the default theme instead of breaking the page.
export const createThemeStore = (storage) => ({
  load: () => {
    if (!storage) return DEFAULT_THEME;
    try {
      const saved = storage.getItem(STORAGE_KEY);
      return isThemeId(saved) ? saved : DEFAULT_THEME;
    } catch {
      return DEFAULT_THEME;
    }
  },
  save: (id) => {
    if (!storage || !isThemeId(id)) return false;
    try {
      storage.setItem(STORAGE_KEY, id);
      return true;
    } catch {
      return false;
    }
  },
});

export const applyTheme = (id, root = document.documentElement) => {
  const theme = isThemeId(id) ? id : DEFAULT_THEME;
  root.dataset.theme = theme;
  return theme;
};
