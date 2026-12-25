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
  container.replaceChildren();
  if (!entries || entries.length === 0) {
    container.hidden = true;
    return;
  }
  container.hidden = false;

  const label = document.createElement("span");
  label.className = "recent-code-label";
  label.textContent = "recent";

  const list = document.createElement("div");
  list.className = "recent-code-list";

  entries.forEach((entry) => {
    const row = document.createElement("div");
    row.className = "recent-code-row";

    const loadButton = document.createElement("button");
    loadButton.type = "button";
    loadButton.className = "recent-code-load";
    loadButton.title = `Load ${displayName(entry)}`;

    const name = document.createElement("span");
    name.className = "recent-code-name";
    name.textContent = displayName(entry);

    const preview = document.createElement("span");
    preview.className = "recent-code-preview";
    preview.textContent = firstVisibleLine(entry.text);

    const progress = document.createElement("span");
    progress.className = "recent-code-progress";
    const cursor = progressStore ? progressStore.load(entry.name, entry.text) : null;
    if (cursor && cursor > 0) {
      const total = Math.max(1, Array.from(entry.text).length);
      progress.textContent = `${Math.min(100, Math.round((cursor / total) * 100))}%`;
    } else {
      progress.textContent = "new";
    }

    loadButton.append(name, preview, progress);
    loadButton.addEventListener("click", () => onSelect(entry));

    const removeButton = document.createElement("button");
    removeButton.type = "button";
    removeButton.className = "recent-code-remove";
    removeButton.textContent = "\u00d7";
    removeButton.setAttribute("aria-label", `Remove ${displayName(entry)}`);
    removeButton.addEventListener("click", () => onRemove(entry));

    row.append(loadButton, removeButton);
    list.appendChild(row);
  });

  container.append(label, list);
};
