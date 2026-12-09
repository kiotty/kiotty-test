import { EN } from "./en.ts";
import type { Key, Language } from "./keys.ts";
import { KO } from "./ko.ts";

const TABLES: Record<Language, Record<Key, string>> = { ko: KO, en: EN };

export function lookupText(key: Key, language: Language): string {
  return TABLES[language][key];
}

export function chooseLanguage(system_language: string): Language {
  return system_language.toLowerCase().startsWith("ko") ? "ko" : "en";
}
