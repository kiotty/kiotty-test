export type Color = "gray" | "black" | "red" | "blue";

export const SYMBOLS: Readonly<Record<Color, string>> = {
  gray: "○",
  black: "▶",
  red: "✕",
  blue: "✓",
};
