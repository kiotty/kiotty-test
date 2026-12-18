// "na" is a line that a passed test never reached (CR-017, UI-714): lighter than "gray" (not run).
export type Color = "gray" | "black" | "red" | "blue" | "na";

export const SYMBOLS: Readonly<Record<Color, string>> = {
  gray: "○",
  black: "▶",
  red: "✕",
  blue: "✓",
  na: "–",
};
