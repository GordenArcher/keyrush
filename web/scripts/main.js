import { GameState } from "./state/game-state.js";
import { createWordBankLibrary } from "./game/words/library/store.js";
import { createCodeLibrary } from "./state/code-library.js";
import { createCodeProgressStore } from "./state/code-progress.js";
import { openCodeModal } from "./ui/code-view/code-modal.js";
import { CodeView } from "./ui/code-view/code-view.js";
import { FocusView } from "./ui/focus-view/focus-view.js";
import { createModalShell } from "./ui/modal/modal.js";
import { createResultsView } from "./ui/results/results.js";
import { createTelemetry } from "./ui/telemetry/telemetry.js";
import { openTextModal } from "./ui/text-modal/text-modal.js";
import { createBankSidebar } from "./ui/bank-sidebar/bank-sidebar.js";
import { openThemePicker } from "./ui/theme-picker/theme-picker.js";
import { createToolbar } from "./ui/toolbar/toolbar.js";
import { openWordsModal } from "./ui/words-modal/words-modal.js";
import { applyTheme, createThemeStore } from "./theme/theme-store.js";
import { themeName } from "./theme/themes.js";

const MODE_WORDS = "words";
const MODE_TIME = "time";
const MODE_CUSTOM = "custom";
const MODE_CODE = "code";
const MAX_UINT32 = 0xffffffff;

const elements = {
  modeGroup: document.getElementById("mode-group"),
  valueGroup: document.getElementById("value-group"),
  optionGroup: document.getElementById("option-group"),
  bankButton: document.querySelector('[data-action="word-banks"]'),
  bankSidebarBackdrop: document.getElementById("bank-sidebar-backdrop"),
  bankSidebar: document.getElementById("bank-sidebar"),
  bankSidebarClose: document.getElementById("bank-sidebar-close"),
  bankSidebarList: document.getElementById("bank-sidebar-list"),
  bankSidebarEmpty: document.getElementById("bank-sidebar-empty"),
  themeButton: document.querySelector('[data-action="themes"]'),
  testSection: document.getElementById("test-section"),
  testMeta: document.getElementById("test-meta"),
  resultsSection: document.getElementById("results-section"),
  activeWord: document.getElementById("active-word"),
  activeLetters: document.getElementById("active-letters"),
  ghost: document.getElementById("ghost"),
  ghostWord: document.getElementById("ghost-word"),
  caret: document.getElementById("caret"),
  pips: document.getElementById("pips"),
  codeLines: document.getElementById("code-lines"),
  statWpm: document.getElementById("stat-wpm"),
  statAccuracy: document.getElementById("stat-acc"),
  statTimeLabel: document.getElementById("stat-time-label"),
  statTime: document.getElementById("stat-time"),
  wpmMeter: document.getElementById("wpm-meter"),
  progress: document.getElementById("progress"),
  progressFill: document.getElementById("progress-fill"),
  progressLabel: document.getElementById("progress-label"),
  resultWpm: document.getElementById("result-wpm"),
  resultAccuracy: document.getElementById("result-acc"),
  resultTime: document.getElementById("result-time"),
  resultChars: document.getElementById("result-chars"),
  nextButton: document.getElementById("next-btn"),
  hintTabLabel: document.getElementById("hint-tab-label"),
  modalBackdrop: document.getElementById("modal-backdrop"),
  modal: document.getElementById("modal"),
  modalTitle: document.getElementById("modal-title"),
  modalBody: document.getElementById("modal-body"),
  modalActions: document.getElementById("modal-actions"),
  modalClose: document.getElementById("modal-close"),
};

const focusView = new FocusView({
  activeWord: elements.activeWord,
  activeLetters: elements.activeLetters,
  ghost: elements.ghost,
  ghostWord: elements.ghostWord,
  caret: elements.caret,
  pips: elements.pips,
});

const codeView = new CodeView({ linesEl: elements.codeLines });

const telemetry = createTelemetry({
  wpmEl: elements.statWpm,
  accuracyEl: elements.statAccuracy,
  timeEl: elements.statTime,
  timeLabelEl: elements.statTimeLabel,
  meterEl: elements.wpmMeter,
  progressEl: elements.progress,
  progressFillEl: elements.progressFill,
  progressLabelEl: elements.progressLabel,
});

const resultsView = createResultsView({
  section: elements.resultsSection,
  wpm: elements.resultWpm,
  accuracy: elements.resultAccuracy,
  time: elements.resultTime,
  chars: elements.resultChars,
});

const modal = createModalShell({
  backdrop: elements.modalBackdrop,
  dialog: elements.modal,
  titleEl: elements.modalTitle,
  bodyEl: elements.modalBody,
  actionsEl: elements.modalActions,
  closeButton: elements.modalClose,
});

const readLocalStorage = () => {
  try {
    return window.localStorage;
  } catch {
    return null;
  }
};
const codeProgress = createCodeProgressStore(readLocalStorage());
const codeLibrary = createCodeLibrary(readLocalStorage());
const wordBanks = createWordBankLibrary(readLocalStorage());
const themeStore = createThemeStore(readLocalStorage());
let currentTheme = applyTheme(themeStore.load());

const renderThemeLabel = () => {
  if (!elements.themeButton) return;
  elements.themeButton.textContent = `\u25d0 ${themeName(currentTheme).toLowerCase()}`;
};
renderThemeLabel();

// Optional ?seed=42 in the URL makes generated word/time sequences repeatable
// without adding toolbar clutter. Successive runs advance from that base seed.
const parseUrlSeed = () => {
  const raw = new URLSearchParams(window.location.search).get("seed");
  if (!raw || !/^\d+$/.test(raw)) return null;
  const value = Number(raw);
  if (!Number.isSafeInteger(value) || value < 0 || value > MAX_UINT32) {
    return null;
  }
  return value >>> 0;
};
const seedBase = parseUrlSeed();
let seededRun = 0;
const nextGeneratedSeed = () =>
  seedBase === null ? undefined : (seedBase + seededRun++) >>> 0;

let game = null;
let currentConfig = null;
let lastToolbarConfig = null;
let customWords = [];
let animationFrame = 0;
let toolbar = null;
let bankSidebar = null;

const saveCodePlace = () => {
  if (!game || !game.isCode()) return;
  if (game.finished || game.typed.length === 0) {
    codeProgress.clear(game.codeName, game.text);
  } else {
    codeProgress.save(game.codeName, game.text, game.typed.length);
  }
};

// Stops the frame loop and swaps the test area for the results card. Finished
// code runs clear their saved place so the next open starts from the top.
// Test section is hidden rather than unmounted so restarting stays cheap.
const finishTest = (now) => {
  if (animationFrame) {
    cancelAnimationFrame(animationFrame);
    animationFrame = 0;
  }
  if (game.isCode()) codeProgress.clear(game.codeName, game.text);
  elements.testSection.hidden = true;
  // Tab retries from results even in fixed modes where it indents while typing.
  elements.hintTabLabel.textContent = "retry test";
  resultsView.show(game, now);
};

// Frame loop stays alive only while a test is running; idle tests do not burn
// battery redrawing static stats. Timed deadlines trip here on an idle frame.
const tick = (now) => {
  animationFrame = 0;
  if (!game || game.finished) return;
  const wasFinished = game.finished;
  game.tick(now);
  if (game.finished && !wasFinished) {
    finishTest(now);
    return;
  }
  telemetry.update(game, now);
  if (game.started && !game.finished) {
    animationFrame = requestAnimationFrame(tick);
  }
};

const ensureTicker = () => {
  if (!animationFrame && game && game.started && !game.finished) {
    animationFrame = requestAnimationFrame(tick);
  }
};

const updateTypingView = () => {
  if (!game) return;
  if (game.isCode()) {
    codeView.update(game);
  } else {
    focusView.update(game.text, game.typed, game.mode);
  }
};

// Shared key-processing tail so word, timed, custom, and code runs all update
// their view, telemetry, saved code progress, and finish transitions the same.
const afterInput = (now) => {
  updateTypingView();
  telemetry.update(game, now);
  if (game.isCode()) saveCodePlace();
  if (game.finished) {
    finishTest(now);
    return;
  }
  ensureTicker();
};

// Starts a fresh test with a new GameState. Generated word/time runs pass an
// explicit seed when ?seed= is present; code/custom reuse exact source text.
// Saved code progress is loaded only when opening from the code modal, never
// on an explicit retry, which must start from the top.
const startTest = (spec, { restoreCodeProgress = false } = {}) => {
  currentConfig = { ...spec };
  if (animationFrame) {
    cancelAnimationFrame(animationFrame);
    animationFrame = 0;
  }
  game = new GameState({
    mode: currentConfig.mode,
    wordCount: currentConfig.wordCount,
    durationSeconds: currentConfig.durationSeconds,
    punctuation: currentConfig.punctuation,
    numbers: currentConfig.numbers,
    seed: currentConfig.seed,
    customWords: currentConfig.customWords || [],
    sourceText: currentConfig.sourceText || "",
    codeName: currentConfig.codeName || "",
  });

  if (game.isCode() && restoreCodeProgress) {
    const saved = codeProgress.load(game.codeName, game.text);
    if (saved !== null && saved > 0 && saved < game.totalChars()) {
      game.restoreProgress(saved);
    }
  }

  resultsView.hide();
  elements.testSection.hidden = false;
  elements.testSection.dataset.mode = currentConfig.mode;
  focusView.reset();
  codeView.reset();
  if (toolbar) toolbar.setActiveMode(currentConfig.mode);
  const fixedMode =
    currentConfig.mode === MODE_CUSTOM || currentConfig.mode === MODE_CODE;
  elements.hintTabLabel.textContent = fixedMode ? "indent" : "restart test";
  elements.testMeta.hidden = !fixedMode;
  elements.testMeta.textContent = fixedMode
    ? game.isCode()
      ? game.codeName === "pasted-code"
        ? "pasted code"
        : game.codeName
      : "custom"
    : "";

  updateTypingView();
  telemetry.update(game, performance.now());
};

const retryCurrent = () => {
  if (!currentConfig) return;
  if (currentConfig.mode === MODE_CUSTOM || currentConfig.mode === MODE_CODE) {
    // Retrying a code test discards the saved stop point so the next run
    // starts from line 1 instead of immediately restoring the old cursor.
    if (currentConfig.mode === MODE_CODE && game && game.isCode()) {
      codeProgress.clear(game.codeName, game.text);
    }
    startTest({ ...currentConfig });
  } else {
    startTest({ ...currentConfig, seed: nextGeneratedSeed() });
  }
};

const startGeneratedFromToolbar = (toolbarConfig) => {
  startTest({
    ...toolbarConfig,
    mode: toolbarConfig.mode === MODE_TIME ? MODE_TIME : MODE_WORDS,
    customWords,
    seed: nextGeneratedSeed(),
  });
};

// Keyboard handling lives at the window level because there is no visible
// input; preventing default on space/backspace keeps the page from scrolling
// or navigating while typing. Open modals own their own key handling.
const handleKeydown = (event) => {
  if (event.metaKey || event.ctrlKey || event.altKey) return;
  if (!game || modal.isOpen()) return;
  if (bankSidebar && bankSidebar.isOpen()) return;

  if (game.finished) {
    if (
      event.key === "Tab" ||
      event.key === "Enter" ||
      event.key === "r" ||
      event.key === "R"
    ) {
      event.preventDefault();
      retryCurrent();
    }
    return;
  }

  if (event.key === "Tab") {
    event.preventDefault();
    if (game.isFixed()) {
      const now = performance.now();
      game.fillIndentation(now);
      afterInput(now);
    } else {
      // Generated word/time runs keep Tab as an active restart shortcut.
      retryCurrent();
    }
    return;
  }

  if (event.key === "Enter") {
    event.preventDefault();
    const now = performance.now();
    if (game.isFixed()) {
      game.enterNewline(now);
    } else {
      game.typeChar(" ", now);
    }
    afterInput(now);
    return;
  }

  if (event.key === "Backspace") {
    event.preventDefault();
    if (game.finished) return;
    game.backspace();
    afterInput(performance.now());
    return;
  }

  // Arrow keys and named keys have multiple codepoints and are ignored; a
  // single Unicode glyph (including surrogate pairs) counts as one key.
  if (Array.from(event.key).length !== 1) return;
  if (game.finished) return;
  event.preventDefault();

  const now = performance.now();
  game.typeChar(event.key, now);
  afterInput(now);
};

toolbar = createToolbar({
  modeGroup: elements.modeGroup,
  valueGroup: elements.valueGroup,
  optionGroup: elements.optionGroup,
  onChange: (nextConfig) => {
    lastToolbarConfig = { ...nextConfig };
    startGeneratedFromToolbar(nextConfig);
  },
  onRequestCustom: () => {
    openTextModal(modal, {
      onSubmit: ({ text }) => {
        const base = lastToolbarConfig || toolbar.getConfig();
        startTest({
          ...base,
          mode: MODE_CUSTOM,
          sourceText: text,
          codeName: "",
          customWords,
          seed: undefined,
        });
      },
    });
  },
  onRequestCode: () => {
    openCodeModal(modal, {
      codeLibrary,
      codeProgress,
      onSubmit: ({ text, name }) => {
        codeLibrary.add(name, text);
        const base = lastToolbarConfig || toolbar.getConfig();
        startTest(
          {
            ...base,
            mode: MODE_CODE,
            sourceText: text,
            codeName: name,
            customWords,
            seed: undefined,
          },
          { restoreCodeProgress: true },
        );
      },
    });
  },
  onRequestWords: () => {
    openWordsModal(modal, {
      currentWords: customWords,
      onSubmit: (words, bankName) => {
        if (words) wordBanks.add(bankName, words);
        customWords = words || [];
        toolbar.setCustomWordsActive(customWords.length > 0);
        if (
          currentConfig &&
          (currentConfig.mode === MODE_WORDS || currentConfig.mode === MODE_TIME)
        ) {
          startGeneratedFromToolbar(lastToolbarConfig || toolbar.getConfig());
        }
      },
    });
  },
});

lastToolbarConfig = toolbar.getConfig();
toolbar.setCustomWordsActive(false);

bankSidebar = createBankSidebar({
  backdrop: elements.bankSidebarBackdrop,
  sidebar: elements.bankSidebar,
  closeButton: elements.bankSidebarClose,
  listEl: elements.bankSidebarList,
  emptyEl: elements.bankSidebarEmpty,
  wordBanks,
  onApply: (entry) => {
    // Applying from the sidebar moves the bank to the top of the saved list
    // so the drawer doubles as a recent-bank history.
    wordBanks.add(entry.name, entry.words);
    customWords = entry.words;
    toolbar.setCustomWordsActive(true);
    startGeneratedFromToolbar(lastToolbarConfig || toolbar.getConfig());
  },
});

if (elements.bankButton) {
  elements.bankButton.addEventListener("click", () => {
    elements.bankButton.blur();
    if (bankSidebar) bankSidebar.open();
  });
}

if (elements.themeButton) {
  elements.themeButton.addEventListener("click", () => {
    elements.themeButton.blur();
    openThemePicker(modal, {
      currentTheme,
      onSelect: (themeId) => {
        currentTheme = applyTheme(themeId);
        themeStore.save(currentTheme);
        renderThemeLabel();
      },
    });
  });
}

elements.nextButton.addEventListener("click", () => {
  elements.nextButton.blur();
  retryCurrent();
});

window.addEventListener("keydown", handleKeydown);
window.addEventListener("resize", () => {
  if (!game || game.finished) return;
  if (game.isCode()) {
    codeView.relayout();
  } else {
    focusView.relayout();
  }
  telemetry.update(game, performance.now());
});

startGeneratedFromToolbar(lastToolbarConfig);
