import assert from "node:assert/strict";
import { test } from "node:test";
import { format } from "../src/core/format.ts";
import { KEYS } from "../src/i18n/keys.ts";
import { TABLES } from "../src/i18n/locale.ts";
import { ERROR_NAMES } from "../src/infra/ipc_values.ts";
import { ERROR_KEYS, errorText } from "../src/presentation/viewModel/error_text.ts";

test("UT-62 both tables have exactly the same keys", () => {
  const expected = [...KEYS].sort();
  assert.deepEqual(Object.keys(TABLES.ko).sort(), expected);
  assert.deepEqual(Object.keys(TABLES.en).sort(), expected);
  assert.equal(new Set(KEYS).size, KEYS.length);
});

test("UT-62 format fills numbered placeholders", () => {
  assert.equal(format("{0}/{1}", ["3", "6"]), "3/6");
  assert.equal(format("{1}{0}", ["a", "b"]), "ba");
  assert.equal(format("plain", []), "plain");
});

test("UT-62 every error code has a sentence in both languages", () => {
  for (const code of ERROR_NAMES) {
    for (const language of ["ko", "en"] as const) {
      const text = errorText({ code, offset: 200, version: 2 }, language);
      assert.ok(text.length > 0 && !text.includes("{"), `${code} ${language}`);
      assert.notEqual(text, ERROR_KEYS[code]);
      assert.ok(!text.includes(code), `${code} ${language}`);
    }
  }
});
