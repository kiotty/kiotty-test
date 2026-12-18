import assert from "node:assert/strict";
import { test } from "node:test";
import type { ColumnValue } from "../src/infra/ipc_values.ts";
import {
  loadColumns,
  moveColumn,
  setStatus,
  toggleColumn,
} from "../src/presentation/viewModel/column_actions.ts";
import { ColumnsViewModel } from "../src/presentation/viewModel/columns_view_model.ts";
import { applyFilter } from "../src/presentation/viewModel/filter_view_model.ts";
import { ReorderDrag } from "../src/presentation/viewModel/reorder_drag.ts";
import { buildTable, type Run } from "../src/presentation/viewModel/table_view_model.ts";
import { createViewer } from "../src/presentation/viewModel/viewer.ts";
import { FakePort } from "./support/fake_port.ts";
import { testRow } from "./support/rows.ts";

const ROWS = [
  { ...testRow(0, "A_PASS", "passes", ["CORE"]), status: "SUCCESS" as const },
  { ...testRow(1, "A_FAIL", "fails", ["CORE"]), status: "FAIL" as const },
  { ...testRow(2, "A_RUN", "runs", []), status: "RUNNING" as const },
];

const order = (columns: ColumnsViewModel) => columns.columns.map((state) => state.column);

test("UT-67 columns fold and unfold one at a time", () => {
  const columns = new ColumnsViewModel();
  columns.toggle("SUITES");
  assert.deepEqual(columns.columns.filter((state) => state.isCollapsed).length, 1);
  assert.ok(columns.columns.find((state) => state.column === "SUITES")?.isCollapsed);
  columns.toggle("SUITES");
  assert.ok(columns.columns.every((state) => !state.isCollapsed));
});

test("UT-67 dragging a column header moves it and ID is never part of the order", async () => {
  const viewer = createViewer(new FakePort(), "ko");
  const drag = new ReorderDrag();
  drag.start(4, 1);
  drag.over(1, 0);
  await moveColumn(viewer, drag.finish(1));
  assert.deepEqual(order(viewer.columns), [
    "CRITERIA",
    "SUMMARY",
    "SUITES",
    "PRE_CONDITIONS",
    "STEPS",
  ]);
  await moveColumn(viewer, { from: 0, to: 9 });
  assert.equal(order(viewer.columns)[0], "CRITERIA");
});

test("UT-67 folded columns show the unfold sentence in the header", () => {
  const columns = new ColumnsViewModel();
  columns.toggle("STEPS");
  const run: Run = {
    caseGroups: [],
    rows: ROWS,
    summary: null,
    error: null,
    isGone: false,
    flashed: new Set(),
    generation: 1,
  };
  const filter = { query: "", suites: new Set<string>(), status: "ALL" as const };
  const input = { run, filter, menu: { isOpen: false, search: "" }, columns: columns.columns };
  const screen = buildTable(input, "ko");
  const steps = screen.columns.find((column) => column.column === "STEPS");
  assert.deepEqual(steps, {
    column: "STEPS",
    label: "과정",
    isCollapsed: true,
    foldText: "과정 열 펼치기",
  });
  assert.equal(screen.summary.find((item) => item.isOn)?.status, "ALL");
});

test("UT-59 status buttons keep only rows in that status and a second press shows all", () => {
  const port = new FakePort();
  const viewer = createViewer(port, "ko");
  const tab = { location: "A/x.ktf", name: "x.ktf", directoryLocation: "A", directoryName: "A" };
  viewer.tabs.open(tab);
  setStatus(viewer, "FAIL");
  const filter = viewer.filters.filterOf("A/x.ktf");
  assert.deepEqual(applyFilter(ROWS, filter).map((row) => row.id), ["A_FAIL"]);
  setStatus(viewer, "RUNNING");
  const running = applyFilter(ROWS, viewer.filters.filterOf("A/x.ktf"));
  assert.deepEqual(running.map((row) => row.id), ["A_RUN"]);
  setStatus(viewer, "RUNNING");
  assert.equal(viewer.filters.filterOf("A/x.ktf").status, "ALL");
  setStatus(viewer, "BOGUS");
  assert.equal(viewer.filters.filterOf("A/x.ktf").status, "ALL");
});

const STORED: readonly ColumnValue[] = [
  { column: "CRITERIA", folding: "SHOWN" },
  { column: "SUMMARY", folding: "FOLDED" },
  { column: "SUITES", folding: "SHOWN" },
  { column: "PRE_CONDITIONS", folding: "SHOWN" },
  { column: "STEPS", folding: "SHOWN" },
];

test("UT-67 stored columns come back and every change is saved once", async () => {
  const port = new FakePort();
  port.columns = { columns: STORED, place: "BESIDE_APP" };
  const viewer = createViewer(port, "ko");
  await loadColumns(viewer);
  assert.deepEqual(viewer.columns.values, STORED);
  assert.equal(viewer.dialog.toast, null);
  await toggleColumn(viewer, "SUMMARY");
  await moveColumn(viewer, { from: 4, to: 0 });
  assert.deepEqual(order(viewer.columns), [
    "STEPS",
    "CRITERIA",
    "SUMMARY",
    "SUITES",
    "PRE_CONDITIONS",
  ]);
  await moveColumn(viewer, { from: 4, to: 4 });
  await moveColumn(viewer, null);
  assert.equal(port.saved.length, 2);
  assert.deepEqual(port.saved[1], viewer.columns.values);
  assert.ok(port.saved[1]?.every((value) => value.folding === "SHOWN"));
});

test("UT-67 a broken stored order keeps the default columns", async () => {
  const port = new FakePort();
  port.columns = { columns: STORED.slice(0, 4), place: "BESIDE_APP" };
  const viewer = createViewer(port, "ko");
  await loadColumns(viewer);
  assert.deepEqual(order(viewer.columns), [
    "SUMMARY",
    "SUITES",
    "PRE_CONDITIONS",
    "STEPS",
    "CRITERIA",
  ]);
});

test("UT-67 a failed save keeps the screen and tells the user once", async () => {
  const port = new FakePort();
  port.saveError = { code: "IO_FAILED" };
  const viewer = createViewer(port, "ko");
  await toggleColumn(viewer, "STEPS");
  assert.ok(viewer.columns.columns.find((state) => state.column === "STEPS")?.isCollapsed);
  assert.equal(viewer.dialog.toast?.tone, "BAD");
  assert.equal(viewer.dialog.toast?.serial, 1);
});

test("UT-67 settings in app data are announced on desktop only", async () => {
  const port = new FakePort();
  port.columns = { columns: STORED, place: "APP_DATA" };
  const desktop = createViewer(port, "ko");
  await loadColumns(desktop);
  assert.equal(desktop.dialog.toast?.tone, "NORMAL");
  assert.match(desktop.dialog.toast?.text ?? "", /kiotty_test/);
  const android = createViewer(port, "ko", "ANDROID");
  await loadColumns(android);
  assert.equal(android.dialog.toast, null);
});
