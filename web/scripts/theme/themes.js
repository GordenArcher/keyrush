export const DEFAULT_THEME = "ember";

export const THEMES = Object.freeze([
  { id: "ember", name: "Ember" },
  { id: "midnight", name: "Midnight" },
  { id: "forest", name: "Forest" },
  { id: "ocean", name: "Ocean" },
  { id: "violet", name: "Violet" },
  { id: "rose", name: "Rose" },
  { id: "copper", name: "Copper" },
  { id: "mono", name: "Mono" },
  { id: "solar", name: "Solar" },
  { id: "paper", name: "Paper" },
]);

export const isThemeId = (id) =>
  THEMES.some((theme) => theme.id === id);

export const themeName = (id) => {
  const theme = THEMES.find((item) => item.id === id);
  return theme ? theme.name : THEMES[0].name;
};
