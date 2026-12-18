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

test("UT-98 case group sentences are put together in both languages", async () => {
  const { axesText } = await import("../src/presentation/viewModel/case_groups.ts");
  const { caseGroup } = await import("./support/cases.ts");
  const one = caseGroup(0, "T1", [["X", ["a", "b", "c", "d", "e", "f", "g", "h"]]]);
  const two = caseGroup(0, "T2", [["X", ["a", "b", "c", "d", "e", "f", "g", "h"]], ["Y", ["p", "q", "r"]]], 2);
  assert.equal(axesText(one, "ko"), "X 8");
  assert.equal(axesText(two, "ko"), "X 8 × Y 3, 제외 2");
  assert.equal(axesText(two, "en"), "X 8 × Y 3, 2 excluded");
  for (const language of ["ko", "en"] as const) {
    assert.ok(Object.values(TABLES[language]).every((text) => text.length > 0));
    assert.ok(errorText({ code: "UNSUPPORTED_VERSION", version: 3 }, language).includes("3"));
  }
  assert.equal(TABLES.ko.MENU_FAILED_TAB, "실패만 새 탭에서 열기");
  assert.equal(TABLES.en.NOT_APPLICABLE, "Does not apply");
});
