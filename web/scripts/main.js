import { GameState } from "./state/game-state.js";
import { FocusView } from "./ui/focus-view/focus-view.js";
import { createResultsView } from "./ui/results/results.js";
import { createTelemetry } from "./ui/telemetry/telemetry.js";
import { createToolbar } from "./ui/toolbar/toolbar.js";

const elements = {
  modeGroup: document.getElementById("mode-group"),
  valueGroup: document.getElementById("value-group"),
  optionGroup: document.getElementById("option-group"),
  testSection: document.getElementById("test-section"),
  resultsSection: document.getElementById("results-section"),
  activeWord: document.getElementById("active-word"),
  activeLetters: document.getElementById("active-letters"),
  ghost: document.getElementById("ghost"),
  ghostWord: document.getElementById("ghost-word"),
  caret: document.getElementById("caret"),
  pips: document.getElementById("pips"),
  statWpm: document.getElementById("stat-wpm"),
  statAccuracy: document.getElementById("stat-acc"),
  statTimeLabel: document.getElementById("stat-time-label"),
  statTime: document.getElementById("stat-time"),
  wpmMeter: document.getElementById("wpm-meter"),
  progress: document.getElementById("progress"),
  progressFill: document.getElementById("progress-fill"),
  resultWpm: document.getElementById("result-wpm"),
  resultAccuracy: document.getElementById("result-acc"),
  resultTime: document.getElementById("result-time"),
  resultChars: document.getElementById("result-chars"),
  nextButton: document.getElementById("next-btn"),
};

const focusView = new FocusView({
  activeWord: elements.activeWord,
  activeLetters: elements.activeLetters,
  ghost: elements.ghost,
  ghostWord: elements.ghostWord,
  caret: elements.caret,
  pips: elements.pips,
});

const telemetry = createTelemetry({
  wpmEl: elements.statWpm,
  accuracyEl: elements.statAccuracy,
  timeEl: elements.statTime,
  timeLabelEl: elements.statTimeLabel,
  meterEl: elements.wpmMeter,
  progressEl: elements.progress,
  progressFillEl: elements.progressFill,
});

const resultsView = createResultsView({
  section: elements.resultsSection,
  wpm: elements.resultWpm,
  accuracy: elements.resultAccuracy,
  time: elements.resultTime,
  chars: elements.resultChars,
});

let game = null;
let config = null;
let animationFrame = 0;

// Halo only changes how the stage looks. Separating it from the gameplay
// settings lets the toolbar update presentation without restarting the run.
const gameplayChanged = (previous, next) =>
  previous.mode !== next.mode ||
  previous.wordCount !== next.wordCount ||
  previous.durationSeconds !== next.durationSeconds ||
  previous.punctuation !== next.punctuation ||
  previous.numbers !== next.numbers;

const applyHalo = (currentConfig) => {
  document.body.classList.toggle("has-halo", Boolean(currentConfig.glow));
};

// Stops the frame loop and swaps the test area for the results card. Test
// section is hidden rather than unmounted so restarting stays cheap.
const finishTest = (now) => {
  if (animationFrame) {
    cancelAnimationFrame(animationFrame);
    animationFrame = 0;
  }
  elements.testSection.hidden = true;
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

// Starts a fresh test with a new GameState. Each run gets a fresh random seed
// unless a caller provides one later for deterministic renders or tests.
const startTest = (nextConfig) => {
  config = { ...nextConfig };
  if (animationFrame) {
    cancelAnimationFrame(animationFrame);
    animationFrame = 0;
  }
  game = new GameState({
    mode: config.mode,
    wordCount: config.wordCount,
    durationSeconds: config.durationSeconds,
    punctuation: config.punctuation,
    numbers: config.numbers,
  });

  resultsView.hide();
  elements.testSection.hidden = false;
  elements.testSection.dataset.mode = config.mode;
  applyHalo(config);
  focusView.reset();
  focusView.update(game.text, game.typed, game.mode);
  telemetry.update(game, performance.now());
};

// Keyboard handling lives at the window level because there is no visible
// input; preventing default on space/backspace keeps the page from scrolling
// or navigating while typing.
const handleKeydown = (event) => {
  if (event.metaKey || event.ctrlKey || event.altKey) return;
  if (!game) return;

  if (event.key === "Tab") {
    event.preventDefault();
    startTest(config);
    return;
  }

  if (event.key === "Enter") {
    if (game.finished) {
      event.preventDefault();
      startTest(config);
    }
    return;
  }

  if (event.key === "Backspace") {
    event.preventDefault();
    if (game.finished) return;
    game.backspace();
    focusView.update(game.text, game.typed, game.mode);
    telemetry.update(game, performance.now());
    return;
  }

  if (event.key.length !== 1) return;
  if (game.finished) return;
  event.preventDefault();

  const now = performance.now();
  game.typeChar(event.key, now);
  focusView.update(game.text, game.typed, game.mode);
  telemetry.update(game, now);

  if (game.finished) {
    finishTest(now);
    return;
  }
  ensureTicker();
};

const toolbar = createToolbar({
  modeGroup: elements.modeGroup,
  valueGroup: elements.valueGroup,
  optionGroup: elements.optionGroup,
  onChange: (nextConfig) => {
    // Only presentation changed (halo): keep the current test, typed progress,
    // and timer untouched instead of generating a new text and losing focus.
    if (config && !gameplayChanged(config, nextConfig)) {
      config = { ...nextConfig };
      applyHalo(config);
      return;
    }
    startTest(nextConfig);
  },
});

elements.nextButton.addEventListener("click", () => {
  elements.nextButton.blur();
  startTest(config);
});

window.addEventListener("keydown", handleKeydown);
window.addEventListener("resize", () => {
  if (game && !game.finished) focusView.relayout();
});

startTest(toolbar.getConfig());
