import { renderRecentList } from "../recent-list/recent-list.js";

const PASTED_NAME = "pasted-code";
const PREVIEW_MAX_CHARS = 72;

const firstVisibleLine = (text) => {
  const line = text.split("\n").find((item) => item.trim().length > 0) || "";
  const trimmed = line.trimStart();
  return trimmed.length > PREVIEW_MAX_CHARS
    ? `${trimmed.slice(0, PREVIEW_MAX_CHARS)}\u2026`
    : trimmed;
};

const displayName = (entry) =>
  entry.name === PASTED_NAME ? "pasted snippet" : entry.name;

// Loads saved cursor progress for each row so users can tell which recent
// source is mid-run and which starts fresh. Rows only load into the composer;
// starting still goes through the normal start-test button.
export const renderRecentCode = ({
  container,
  entries,
  progressStore,
  onSelect,
  onRemove,
}) => {
  const items = (entries || []).map((entry) => {
    const cursor = progressStore
      ? progressStore.load(entry.name, entry.text)
      : null;
    let meta = "new";
    if (cursor && cursor > 0) {
      const total = Math.max(1, Array.from(entry.text).length);
      meta = `${Math.min(100, Math.round((cursor / total) * 100))}%`;
    }
    return {
      name: displayName(entry),
      preview: firstVisibleLine(entry.text),
      meta,
      value: entry,
    };
  });
  renderRecentList({
    container,
    labelText: "recent",
    items,
    onSelect,
    onRemove,
  });
};
