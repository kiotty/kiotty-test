export const KEYS = ["APP_TITLE", "OPEN_DIRECTORY", "NO_DIRECTORY"] as const;

export type Key = (typeof KEYS)[number];

export type Language = "ko" | "en";
