// Standard WPM definition (5 chars per word) so scores compare with typing
// sites. Guarding elapsed <= 0 avoids an infinite result when the test has not
// measured any time yet.
export const computeWpm = (correctChars, elapsedSeconds) => {
  if (elapsedSeconds <= 0) return 0;
  const CHARS_PER_WORD = 5;
  const SECONDS_PER_MINUTE = 60;
  const minutes = elapsedSeconds / SECONDS_PER_MINUTE;
  return correctChars / CHARS_PER_WORD / minutes;
};

// Accuracy is based on raw keypresses, so fixing a typo with backspace still
// costs accuracy. Zero keys returns 0 here; the UI decides whether to display
// 100% before the test starts.
export const computeAccuracy = (keys, mistakes) => {
  if (keys <= 0) return 0;
  const PERCENT = 100;
  return (PERCENT * (keys - mistakes)) / keys;
};
