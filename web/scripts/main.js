import { GameState } from "./state/game-state.js";
import {
  formatLiveTime,
  formatPercent,
  formatWpm,
} from "./ui/format/format.js";
import { createResultsView } from "./ui/results/results.js";
import { createToolbar } from "./ui/toolbar/toolbar.js";
import { WordsView } from "./ui/words-view/words-view.js";

const MODE_WORDS = "words";
const MODE_TIME = "time";

const elements = {
  app: document.getElementById("app"),
  modeGroup: document.getElementById("mode-group"),
  valueGroup: document.getElementById("value-group"),
  optionGroup: document.getElementById("option-group"),
  testSection: document.getElementById("test-section"),
  resultsSection: document.getElementById("results-section"),
  testLabel: document.getElementById("test-label"),
  wordsViewport: document.getElementById("words-viewport"),
  words: document.getElementById("words"),
  caret: document.getElementById("caret"),
  statWpm: document.getElementById("stat-wpm"),
  statAccuracy: document.getElementById("stat-acc"),
  statTimeLabel: document.getElementById("stat-time-label"),
  statTime: document.getElementById("stat-time"),
  progress: document.getElementById("progress"),
  progressFill: document.getElementById("progress-fill"),
  resultWpm: document.getElementById("result-wpm"),
  resultAccuracy: document.getElementById("result-acc"),
  resultTime: document.getElementById("result-time"),
  resultChars: document.getElementById("result-chars"),
  nextButton: document.getElementById("next-btn"),
};

const wordsView = new WordsView({
  viewport: elements.wordsViewport,
  words: elements.words,
  caret: elements.caret,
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

const testLabelFor = (currentConfig) => {
  if (currentConfig.mode === MODE_TIME) {
    return `${currentConfig.durationSeconds}s timed`;
  }
  const suffix = currentConfig.wordCount === 1 ? " word" : " words";
  return `${currentConfig.wordCount}${suffix}`;
};

// Updates the live stats row and timed progress bar. Accuracy is shown as
// 100% before the first key even though the stats helper guards zero keys as 0.
const updateLiveStats = (now) => {
  const accuracy = game.keys === 0 ? 100 : game.accuracy();
  elements.statWpm.textContent = formatWpm(game.wpm(now));
  elements.statAccuracy.textContent = formatPercent(accuracy);
  const timeValue =
    game.mode === MODE_TIME ? game.remainingSeconds(now) : game.elapsedSeconds(now);
  elements.statTime.textContent = formatLiveTime(timeValue);

  if (game.mode === MODE_TIME) {
    const total = game.durationSeconds || 1;
    const progress = Math.min(1, Math.max(0, game.elapsedSeconds(now) / total));
    elements.progressFill.style.width = `${(progress * 100).toFixed(1)}%`;
    elements.progress.setAttribute("aria-valuenow", String(Math.round(progress * 100)));
  }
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
  updateLiveStats(now);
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
  elements.testLabel.textContent = testLabelFor(config);
  elements.statTimeLabel.textContent = config.mode === MODE_TIME ? "left" : "time";
  elements.progress.hidden = config.mode !== MODE_TIME;
  elements.progressFill.style.width = "0%";
  elements.progress.setAttribute("aria-valuenow", "0");

  wordsView.setText(game.text);
  wordsView.update(game.typed);
  updateLiveStats(performance.now());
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
    wordsView.update(game.typed);
    updateLiveStats(performance.now());
    return;
  }

  if (event.key.length !== 1) return;
  if (game.finished) return;
  event.preventDefault();

  const now = performance.now();
  game.typeChar(event.key, now);
  // Timed mode extends text by creating a new string; setText skips the
  // rebuild when the text reference content is unchanged on normal keys.
  wordsView.setText(game.text);
  wordsView.update(game.typed);
  updateLiveStats(now);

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
  onChange: (nextConfig) => startTest(nextConfig),
});

elements.nextButton.addEventListener("click", () => {
  elements.nextButton.blur();
  startTest(config);
});

window.addEventListener("keydown", handleKeydown);
window.addEventListener("resize", () => {
  if (game && !game.finished) wordsView.relayout();
});

startTest(toolbar.getConfig());
