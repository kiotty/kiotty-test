import type { Key, Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type { ErrorName, ErrorValue } from "../../infra/ipc_values.ts";

export const ERROR_KEYS: Readonly<Record<ErrorName, Key>> = {
  NOT_TEST_FILE: "ERROR_NOT_TEST_FILE",
  UNSUPPORTED_VERSION: "ERROR_UNSUPPORTED_VERSION",
  CORRUPTED_RECORD: "ERROR_CORRUPTED_RECORD",
  DIRECTORY_NOT_FOUND: "ERROR_DIRECTORY_NOT_FOUND",
  ACCESS_DENIED: "ERROR_ACCESS_DENIED",
  FILE_NOT_FOUND: "ERROR_FILE_NOT_FOUND",
  FILE_IN_USE: "ERROR_FILE_IN_USE",
  IO_FAILED: "ERROR_IO_FAILED",
  TOO_MANY_DIRECTORIES: "ERROR_TOO_MANY_DIRECTORIES",
  BROKEN_SETTINGS: "ERROR_BROKEN_SETTINGS",
};

export function errorText(error: ErrorValue, language: Language): string {
  const detail = String(error.offset ?? error.version ?? "");
  return lookupText(ERROR_KEYS[error.code], language, [detail]);
}
