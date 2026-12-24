const WORD_COUNTS = [10, 25, 50, 100];
const TIME_DURATIONS = [15, 30, 60];
const MODE_WORDS = "words";
const MODE_TIME = "time";
const DEFAULT_CONFIG = Object.freeze({
  mode: MODE_WORDS,
  wordCount: 25,
  durationSeconds: 30,
  punctuation: false,
  numbers: false,
  glow: true,
});

// Drives the settings toolbar and reports complete config snapshots on change.
// Keeping word count and duration separately means switching modes restores the
// last value picked in each mode instead of resetting to defaults.
export const createToolbar = ({ modeGroup, valueGroup, optionGroup, onChange }) => {
  const config = { ...DEFAULT_CONFIG };

  // Selecting a chip should not leave focus on it, otherwise the next typed
  // space or Enter would activate the button instead of typing into the test.
  const blurButton = (button) => button.blur();

  const renderMode = () => {
    modeGroup.querySelectorAll("[data-mode]").forEach((button) => {
      const isActive = button.dataset.mode === config.mode;
      button.classList.toggle("active", isActive);
      button.setAttribute("aria-pressed", String(isActive));
    });
  };

  const renderOptions = () => {
    optionGroup.querySelectorAll("[data-option]").forEach((button) => {
      const isActive = Boolean(config[button.dataset.option]);
      button.classList.toggle("active", isActive);
      button.setAttribute("aria-pressed", String(isActive));
    });
  };

  const renderValues = () => {
    valueGroup.replaceChildren();
    const values = config.mode === MODE_WORDS ? WORD_COUNTS : TIME_DURATIONS;
    values.forEach((value) => {
      const button = document.createElement("button");
      button.type = "button";
      button.className = "chip";
      button.textContent = String(value);
      const isActive =
        config.mode === MODE_WORDS
          ? config.wordCount === value
          : config.durationSeconds === value;
      button.classList.toggle("active", isActive);
      button.setAttribute("aria-pressed", String(isActive));
      button.addEventListener("click", () => {
        blurButton(button);
        if (config.mode === MODE_WORDS) {
          config.wordCount = value;
        } else {
          config.durationSeconds = value;
        }
        renderValues();
        onChange({ ...config });
      });
      valueGroup.appendChild(button);
    });
  };

  // Every control follows the same flow: update config, refresh active states,
  // then notify the app to start a fresh test with the new settings.
  const syncControls = () => {
    renderMode();
    renderOptions();
    renderValues();
  };

  modeGroup.querySelectorAll("[data-mode]").forEach((button) => {
    button.addEventListener("click", () => {
      blurButton(button);
      if (config.mode === button.dataset.mode) return;
      config.mode = button.dataset.mode;
      syncControls();
      onChange({ ...config });
    });
  });

  optionGroup.querySelectorAll("[data-option]").forEach((button) => {
    button.addEventListener("click", () => {
      blurButton(button);
      const option = button.dataset.option;
      config[option] = !config[option];
      syncControls();
      onChange({ ...config });
    });
  });

  syncControls();

  return {
    getConfig: () => ({ ...config }),
  };
};
