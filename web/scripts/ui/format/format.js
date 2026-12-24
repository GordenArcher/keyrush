// Formatting lives in one place so the live stats row and results card agree
// on precision. Fixed decimals stop the live time from jittering as digits
// change; tabular-nums in CSS handles the rest of the alignment.
export const formatWpm = (value) => String(Math.round(value));

export const formatPercent = (value) => `${Math.round(value)}%`;

export const formatLiveTime = (value) => `${value.toFixed(1)}s`;

export const formatWholeTime = (value) => `${Math.round(value)}s`;
