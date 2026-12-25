const WORD_COUNTS = [10, 25, 50, 100];
const TIME_DURATIONS = [15, 30, 60];
const MODE_WORDS = "words";
const MODE_TIME = "time";
const LAUNCH_CUSTOM = "custom";
const LAUNCH_CODE = "code";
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
// last value picked in each mode instead of resetting to defaults. Custom
// text/code buttons open composer modals instead of mutating config directly.
export const createToolbar = ({
  modeGroup,
  valueGroup,
  optionGroup,
  onChange,
  onRequestCustom,
  onRequestCode,
  onRequestWords,
}) => {
  const config = { ...DEFAULT_CONFIG };
  let activeMode = config.mode;
  let customWordsActive = false;
  const customWordsButton = optionGroup.querySelector(
    '[data-action="custom-words"]',
  );

  // Selecting a chip should not leave focus on it, otherwise the next typed
  // space or Enter would activate the button instead of typing into the test.
  const blurButton = (button) => button.blur();

  const renderMode = () => {
    modeGroup
      .querySelectorAll("[data-mode], [data-launch]")
      .forEach((button) => {
        const mode = button.dataset.mode || button.dataset.launch;
        const isActive = mode === activeMode;
        button.classList.toggle("active", isActive);
        button.setAttribute("aria-pressed", String(isActive));
      });
    const fixedMode = activeMode === LAUNCH_CUSTOM || activeMode === LAUNCH_CODE;
    valueGroup.hidden = fixedMode;
    // Punctuation/numbers/custom-word-bank controls only apply to generated
    // modes; halo stays available everywhere as presentation only.
    optionGroup.querySelectorAll("[data-option]").forEach((button) => {
      button.disabled = fixedMode && button.dataset.option !== "glow";
    });
    if (customWordsButton) customWordsButton.disabled = fixedMode;
  };

  const renderOptions = () => {
    optionGroup.querySelectorAll("[data-option]").forEach((button) => {
      const isActive = Boolean(config[button.dataset.option]);
      button.classList.toggle("active", isActive);
      button.setAttribute("aria-pressed", String(isActive));
    });
    if (customWordsButton) {
      customWordsButton.classList.toggle("active", customWordsActive);
      customWordsButton.setAttribute("aria-pressed", String(customWordsActive));
    }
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
      const mode = button.dataset.mode;
      // Compare against activeMode rather than config.mode so returning from
      // a custom/code test to words/time still starts a fresh generated test.
      if (activeMode === mode) return;
      activeMode = mode;
      config.mode = mode;
      syncControls();
      onChange({ ...config });
    });
  });

  modeGroup.querySelectorAll("[data-launch]").forEach((button) => {
    button.addEventListener("click", () => {
      blurButton(button);
      if (button.dataset.launch === LAUNCH_CUSTOM) {
        if (onRequestCustom) onRequestCustom();
      } else if (button.dataset.launch === LAUNCH_CODE) {
        if (onRequestCode) onRequestCode();
      }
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

  if (customWordsButton) {
    customWordsButton.addEventListener("click", () => {
      blurButton(customWordsButton);
      if (onRequestWords) onRequestWords();
    });
  }

  syncControls();

  return {
    getConfig: () => ({ ...config }),
    setActiveMode: (mode) => {
      activeMode = mode;
      renderMode();
    },
    setCustomWordsActive: (active) => {
      customWordsActive = Boolean(active);
      if (customWordsButton) {
        customWordsButton.classList.toggle("active", customWordsActive);
        customWordsButton.setAttribute("aria-pressed", String(customWordsActive));
      }
    },
  };
};
