import { renderRecentList } from "../recent-list/recent-list.js";

const PREVIEW_WORD_COUNT = 8;

const bankItems = (entries) =>
  (entries || []).map((entry) => {
    const previewWords = entry.words.slice(0, PREVIEW_WORD_COUNT);
    const suffix = entry.words.length > PREVIEW_WORD_COUNT ? "\u2026" : "";
    const count = entry.words.length;
    return {
      name: entry.name,
      preview: `${previewWords.join(", ")}${suffix}`,
      meta: `${count} word${count === 1 ? "" : "s"}`,
      value: entry,
    };
  });

// Right-side word-bank drawer. Clicking a saved bank applies it immediately
// and starts the last generated mode, so the drawer closes after selection
// instead of asking for a second apply step.
export const createBankSidebar = ({
  backdrop,
  sidebar,
  closeButton,
  listEl,
  emptyEl,
  wordBanks,
  onApply,
}) => {
  let open = false;

  const close = () => {
    if (!open) return;
    open = false;
    backdrop.hidden = true;
    sidebar.hidden = true;
  };

  const refresh = () => {
    const entries = wordBanks.list();
    renderRecentList({
      container: listEl,
      labelText: "saved banks",
      items: bankItems(entries),
      onSelect: (entry) => {
        onApply(entry);
        close();
      },
      onRemove: (entry) => {
        wordBanks.remove(entry.name, entry.words);
        refresh();
      },
    });
    emptyEl.hidden = entries.length > 0;
  };

  const show = () => {
    open = true;
    refresh();
    backdrop.hidden = false;
    sidebar.hidden = false;
    // Focus the first bank when present so keyboard users can apply quickly;
    // otherwise land on Close so Escape or Enter has an obvious target.
    requestAnimationFrame(() => {
      const firstLoad = listEl.querySelector(".recent-list-load");
      (firstLoad || closeButton).focus();
    });
  };

  closeButton.addEventListener("click", close);
  backdrop.addEventListener("mousedown", (event) => {
    if (event.target === backdrop) close();
  });
  document.addEventListener("keydown", (event) => {
    if (!open || event.key !== "Escape") return;
    event.preventDefault();
    close();
  });

  return { open: show, close, isOpen: () => open };
};
