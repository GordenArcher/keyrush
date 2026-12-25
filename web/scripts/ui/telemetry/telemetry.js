import {
  findCursorLine,
  splitCodeLines,
} from "../../game/code/lines.js";
import {
  formatLiveTime,
  formatPercent,
  formatWpm,
} from "../format/format.js";

const MODE_TIME = "time";
const MAX_METER_WPM = 120;
const TIMED_WARNING_SECONDS = 5;

// Owns the right-side telemetry rail: WPM with its fill meter, accuracy, time
// or countdown, plus the timed/code progress bar and code line counter.
export const createTelemetry = ({
  wpmEl,
  accuracyEl,
  timeEl,
  timeLabelEl,
  meterEl,
  progressEl,
  progressFillEl,
  progressLabelEl,
}) => ({
  update: (game, now) => {
    const accuracy = game.keys === 0 ? 100 : game.accuracy();
    const wpmValue = game.wpm(now);
    wpmEl.textContent = formatWpm(wpmValue);
    accuracyEl.textContent = formatPercent(accuracy);

    const isTimed = game.mode === MODE_TIME;
    const isCode = game.isCode();
    const timeValue = isTimed
      ? game.remainingSeconds(now)
      : game.elapsedSeconds(now);
    timeEl.textContent = formatLiveTime(timeValue);
    timeLabelEl.textContent = isTimed ? "left" : "time";

    // Meter fills against a 120 WPM visual ceiling; clamp so fast bursts or
    // tiny elapsed times cannot push the bar outside its track.
    const meterPercent = Math.min(
      100,
      Math.max(0, (wpmValue / MAX_METER_WPM) * 100),
    );
    meterEl.style.width = `${meterPercent.toFixed(1)}%`;

    // Countdown turns coral near the deadline so timed urgency reads at a
    // glance before the results card replaces the stage.
    const showWarning =
      isTimed && game.started && !game.finished && timeValue <= TIMED_WARNING_SECONDS;
    timeEl.classList.toggle("warning", showWarning);

    progressEl.hidden = !(isTimed || isCode);
    if (progressLabelEl) progressLabelEl.hidden = !isCode;
    if (isTimed) {
      const total = game.durationSeconds || 1;
      const progress = Math.min(1, Math.max(0, game.elapsedSeconds(now) / total));
      progressFillEl.style.width = `${(progress * 100).toFixed(1)}%`;
      progressEl.setAttribute(
        "aria-valuenow",
        String(Math.round(progress * 100)),
      );
    } else if (isCode) {
      // Code mode has no clock bar; progress tracks typed characters while
      // the label shows the active line / total physical lines.
      const chars = Array.from(game.text);
      const lines = splitCodeLines(chars);
      const cursorLine = findCursorLine(lines, game.typed.length);
      const totalLines = Math.max(1, lines.length);
      const ratio = Math.min(
        1,
        Math.max(0, game.typed.length / Math.max(1, chars.length)),
      );
      progressFillEl.style.width = `${(ratio * 100).toFixed(1)}%`;
      progressEl.setAttribute(
        "aria-valuenow",
        String(Math.round(ratio * 100)),
      );
      if (progressLabelEl) {
        progressLabelEl.textContent = `${Math.min(cursorLine + 1, totalLines)}/${totalLines}`;
      }
    }
  },
});
