import assert from "node:assert/strict";
import { test } from "node:test";
import type { GroupRowScreen } from "../src/presentation/viewModel/case_groups.ts";
import type { Filter } from "../src/presentation/viewModel/filter_view_model.ts";
import { buildTable, type TableScreen } from "../src/presentation/viewModel/table_view_model.ts";
import { runOf, twoAxisRows } from "./support/cases.ts";

const CLOSED = { isOpen: false, search: "" };
const ALL: Filter = { query: "", suites: new Set(), status: "ALL" };

function screen(filter: Partial<Filter>): TableScreen {
  const { group, rows } = twoAxisRows();
  return buildTable({ run: runOf([group], rows), filter: { ...ALL, ...filter }, menu: CLOSED, columns: [] }, "ko");
}

function groupRow(table: TableScreen): GroupRowScreen | undefined {
  return table.rows.find((row): row is GroupRowScreen => row.kind === "GROUP");
}

const tallies = (row: GroupRowScreen | undefined) => row?.tallies.map((tally) => [tally.status, tally.count]);

test("UT-93 a case group is one row at the place of its first case", () => {
  const table = screen({});
  assert.deepEqual(table.rows.map((row) => row.kind), ["TEST", "GROUP", "TEST"]);
  const row = groupRow(table);
  assert.equal(row?.index, 1);
  assert.equal(row?.axesText, "X 2 × Y 3, 제외 2");
  assert.equal(row?.color, "red");
  assert.deepEqual(tallies(row), [["SUCCESS", 3], ["FAIL", 1]]);
  assert.deepEqual(row?.steps.map((line) => [line.text, line.note]), [["1 Open", "4/4"], ["2 Write", "3/4"]]);
  assert.equal(row?.criteria[0]?.text, "시나리오 2개, 통과조건 0개");
  assert.equal(table.shownText, "6 / 6 개 표시");
});

test("UT-93 search, status and suite filters count cases", () => {
  const searched = screen({ query: "T2[*,p]" });
  assert.deepEqual(tallies(groupRow(searched)), [["SUCCESS", 2]]);
  assert.equal(groupRow(searched)?.color, "blue");
  assert.deepEqual(groupRow(searched)?.steps.map((line) => line.note), ["2/2", "2/2"]);
  assert.equal(searched.shownText, "2 / 6 개 표시");
  const failed = screen({ status: "FAIL" });
  assert.deepEqual(tallies(groupRow(failed)), [["FAIL", 1]]);
  assert.deepEqual(failed.rows.map((row) => row.kind), ["GROUP"]);
  const suite = screen({ suites: new Set(["S1"]) });
  assert.deepEqual(tallies(groupRow(suite)), [["SUCCESS", 1]]);
  const none = screen({ query: "T2[C,*]" });
  assert.equal(groupRow(none), undefined);
  assert.equal(none.rows.length, 0);
});
