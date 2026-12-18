import assert from "node:assert/strict";
import { test } from "node:test";
import {
  applyFilter,
  FilterViewModel,
  SuiteMenuViewModel,
} from "../src/presentation/viewModel/filter_view_model.ts";
import { buildTable, type Run } from "../src/presentation/viewModel/table_view_model.ts";
import { testRow } from "./support/rows.ts";

const ROWS = [
  testRow(0, "APP_INIT", "앱을 초기화한다", ["SMOKE", "CORE"]),
  testRow(1, "APP_SUM", "합계를 계산한다", ["MATH"]),
  testRow(2, "app_sum", "소문자", ["MATH"]),
  testRow(3, "IO_READ", "읽는다", ["IO"]),
];

const EMPTY: Run = {
  caseGroups: [],
  rows: [],
  summary: null,
  error: null,
  isGone: false,
  flashed: new Set(),
  generation: 1,
};

function shown(query: string, suites: string[] = []): string[] {
  const filter = { query, suites: new Set(suites), status: "ALL" as const };
  return applyFilter(ROWS, filter).map((row) => row.id);
}

test("UT-59 search keeps rows whose whole ID or summary matches", () => {
  assert.deepEqual(shown("APP_*"), ["APP_INIT", "APP_SUM"]);
  assert.deepEqual(shown("app_*"), ["app_sum"]);
  assert.deepEqual(shown("APP_S?M"), ["APP_SUM"]);
  assert.deepEqual(shown("*초기화*"), ["APP_INIT"]);
  assert.deepEqual(shown("INIT"), []);
  assert.deepEqual(shown(""), ["APP_INIT", "APP_SUM", "app_sum", "IO_READ"]);
});

test("UT-59 suite tags keep rows in any chosen suite and combine with search", () => {
  assert.deepEqual(shown("", ["MATH"]), ["APP_SUM", "app_sum"]);
  assert.deepEqual(shown("", ["MATH", "IO"]), ["APP_SUM", "app_sum", "IO_READ"]);
  assert.deepEqual(shown("APP_*", ["MATH"]), ["APP_SUM"]);
});

test("UT-59 each tab keeps its own filter", () => {
  const filters = new FilterViewModel();
  filters.setQuery("A/x.ktf", "APP_*");
  filters.toggleSuite("B/x.ktf", "IO");
  assert.equal(filters.filterOf("A/x.ktf").query, "APP_*");
  assert.equal(filters.filterOf("A/x.ktf").suites.size, 0);
  assert.equal(filters.filterOf("B/x.ktf").query, "");
  assert.deepEqual([...filters.filterOf("B/x.ktf").suites], ["IO"]);
  filters.toggleSuite("B/x.ktf", "IO");
  assert.equal(filters.filterOf("B/x.ktf").suites.size, 0);
});

test("UT-59 the suite popup lists suites that contain the search text", () => {
  const run = { ...EMPTY, rows: ROWS };
  const filter = { query: "", suites: new Set(["MATH"]), status: "ALL" as const };
  const menu = new SuiteMenuViewModel();
  menu.toggle();
  menu.search("o");
  const screen = buildTable({ run, filter, menu: menu.menu, columns: [] }, "ko");
  assert.ok(screen.suite.isOpen);
  assert.deepEqual(screen.suite.choices.map((choice) => choice.name), ["CORE", "IO", "SMOKE"]);
  assert.deepEqual(screen.suite.chosen, ["MATH"]);
  assert.equal(screen.suite.buttonText, "Suite: 1개 선택");
  menu.search("m");
  const found = buildTable({ run, filter, menu: menu.menu, columns: [] }, "ko").suite.choices;
  assert.deepEqual(found, [{ name: "MATH", isOn: true }, { name: "SMOKE", isOn: false }]);
  menu.close();
  assert.deepEqual(menu.menu, { isOpen: false, search: "" });
});

test("UT-59 each row shows its own suites", () => {
  const run = { ...EMPTY, rows: ROWS };
  const filter = { query: "", suites: new Set(["CORE"]), status: "ALL" as const };
  const menu = { isOpen: false, search: "" };
  const rows = buildTable({ run, filter, menu, columns: [] }, "en").rows;
  assert.deepEqual(rows[0]?.suites, [
    { name: "SMOKE", isOn: false },
    { name: "CORE", isOn: true },
  ]);
});

test("UT-59 suite search ignores case, reports no match, and choices can be undone", () => {
  const rows = [...ROWS, testRow(4, "EXT_ONE", "확장", ["Math_Ext"])];
  const run = { ...EMPTY, rows };
  const filters = new FilterViewModel();
  const menu = new SuiteMenuViewModel();
  const choices = () => {
    const filter = filters.filterOf("A/x.ktf");
    return buildTable({ run, filter, menu: menu.menu, columns: [] }, "ko").suite;
  };
  menu.toggle();
  for (const text of ["math", "MATH"]) {
    menu.search(text);
    assert.deepEqual(choices().choices.map((choice) => choice.name), ["MATH", "Math_Ext"]);
  }
  menu.search("zzz");
  assert.deepEqual(choices().choices, []);
  assert.equal(choices().noMatchText, "맞는 Suite가 없습니다.");
  filters.toggleSuite("A/x.ktf", "MATH");
  filters.toggleSuite("A/x.ktf", "MATH");
  assert.equal(filters.filterOf("A/x.ktf").suites.size, 0);
  filters.toggleSuite("A/x.ktf", "MATH");
  filters.toggleSuite("A/x.ktf", "IO");
  filters.clearSuites("A/x.ktf");
  assert.equal(filters.filterOf("A/x.ktf").suites.size, 0);
  menu.close();
  assert.deepEqual(menu.menu, { isOpen: false, search: "" });
});
