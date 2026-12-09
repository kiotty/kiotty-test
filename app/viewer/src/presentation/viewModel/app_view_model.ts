import type { Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";

export interface AppScreen {
  readonly title: string;
  readonly empty_message: string;
  readonly open_label: string;
}

export function buildAppScreen(language: Language): AppScreen {
  return {
    title: lookupText("APP_TITLE", language),
    empty_message: lookupText("NO_DIRECTORY", language),
    open_label: lookupText("OPEN_DIRECTORY", language),
  };
}
