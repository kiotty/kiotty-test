import { format } from "../core/format.ts";
import { EN } from "./en.ts";
import type { Key, Language } from "./keys.ts";
import { KO } from "./ko.ts";

export const TABLES: Readonly<Record<Language, Readonly<Record<Key, string>>>> = { ko: KO, en: EN };

export function lookupText(key: Key, language: Language, args: readonly string[] = []): string {
  return format(TABLES[language][key], args);
}

export function chooseLanguage(system_language: string): Language {
  return system_language.toLowerCase().startsWith("ko") ? "ko" : "en";
}

export function otherLanguage(language: Language): Language {
  return language === "ko" ? "en" : "ko";
}
