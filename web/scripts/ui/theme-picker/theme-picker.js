import { THEMES } from "../../theme/themes.js";

// Theme cards carry their own data-theme attribute so each preview is painted
// with that theme's CSS variables without switching the document root first.
export const openThemePicker = (modal, { currentTheme, onSelect }) => {
  const body = document.createElement("div");
  body.className = "theme-grid";

  THEMES.forEach((theme) => {
    const button = document.createElement("button");
    button.type = "button";
    const selected = theme.id === currentTheme;
    button.className = `theme-card${selected ? " active" : ""}`;
    button.dataset.theme = theme.id;
    button.setAttribute("aria-pressed", String(selected));
    // Opening the picker should land keyboard focus on the active palette so
    // arrow/tab navigation starts from the current choice instead of Ember.
    if (selected) button.setAttribute("autofocus", "");

    const sample = document.createElement("span");
    sample.className = "theme-card-sample";
    sample.textContent = "Aa";

    const swatches = document.createElement("span");
    swatches.className = "theme-swatches";
    ["accent", "success", "text-mid"].forEach((token) => {
      const swatch = document.createElement("span");
      swatch.className = `theme-swatch theme-swatch-${token}`;
      swatches.appendChild(swatch);
    });

    const preview = document.createElement("span");
    preview.className = "theme-card-preview";
    preview.append(sample, swatches);

    const name = document.createElement("span");
    name.className = "theme-card-name";
    name.textContent = theme.name;
    button.append(preview, name);

    button.addEventListener("click", () => {
      onSelect(theme.id);
      modal.close();
    });
    body.appendChild(button);
  });

  modal.open({
    title: "Theme",
    body,
    actions: [{ label: "close", onClick: () => modal.close() }],
  });
};
