import {
  formatPercent,
  formatWholeTime,
  formatWpm,
} from "../format/format.js";

// Renders the finished-test card from a frozen GameState. Stats are read with
// the finish timestamp so the values stay stable while the player reads them.
export const createResultsView = ({ section, wpm, accuracy, time, chars }) => ({
  show: (game, now) => {
    wpm.textContent = formatWpm(game.wpm(now));
    // Zero typed keys is a no-op test; showing 100% is less alarming than 0%
    // while the underlying stats helper keeps its divide-by-zero guard.
    const accuracyValue = game.keys === 0 ? 100 : game.accuracy();
    accuracy.textContent = formatPercent(accuracyValue);
    time.textContent = formatWholeTime(game.elapsedSeconds(now));
    chars.textContent = String(game.correctChars());
    section.hidden = false;
  },
  hide: () => {
    section.hidden = true;
  },
});
