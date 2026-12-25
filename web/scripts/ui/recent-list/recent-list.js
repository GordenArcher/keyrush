// Shared recent row list for code sources and word banks. Feature adapters
// build the preview/meta text and pass the original record as each item value,
// keeping load/remove callbacks free of DOM concerns.
export const renderRecentList = ({
  container,
  labelText,
  items,
  onSelect,
  onRemove,
}) => {
  container.replaceChildren();
  if (!items || items.length === 0) {
    container.hidden = true;
    return;
  }
  container.hidden = false;

  const label = document.createElement("span");
  label.className = "recent-list-label";
  label.textContent = labelText;

  const list = document.createElement("div");
  list.className = "recent-list";

  items.forEach((item) => {
    const row = document.createElement("div");
    row.className = "recent-list-row";

    const loadButton = document.createElement("button");
    loadButton.type = "button";
    loadButton.className = "recent-list-load";
    loadButton.title = `Load ${item.name}`;

    const name = document.createElement("span");
    name.className = "recent-list-name";
    name.textContent = item.name;

    const preview = document.createElement("span");
    preview.className = "recent-list-preview";
    preview.textContent = item.preview;

    const meta = document.createElement("span");
    meta.className = "recent-list-meta";
    meta.textContent = item.meta;

    loadButton.append(name, preview, meta);
    loadButton.addEventListener("click", () => onSelect(item.value));

    const removeButton = document.createElement("button");
    removeButton.type = "button";
    removeButton.className = "recent-list-remove";
    removeButton.textContent = "\u00d7";
    removeButton.setAttribute("aria-label", `Remove ${item.name}`);
    removeButton.addEventListener("click", () => onRemove(item.value));

    row.append(loadButton, removeButton);
    list.appendChild(row);
  });

  container.append(label, list);
};
