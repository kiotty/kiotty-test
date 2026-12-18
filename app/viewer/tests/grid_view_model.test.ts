import assert from "node:assert/strict";
import { test } from "node:test";
import type { CaseGroupValue, TestRow } from "../src/infra/ipc_values.ts";
import { buildAppScreen } from "../src/presentation/viewModel/app_view_model.ts";
import * as groups from "../src/presentation/viewModel/group_actions.ts";
import {
  buildGrid,
  chooseAxis,
  fixAxis,
  type GridChoice,
  type GridScreen,
} from "../src/presentation/viewModel/grid_view_model.ts";
import { caseGroup, caseRow } from "./support/cases.ts";
import { openedViewer } from "./support/viewer.ts";

const ALL = { query: "", status: "ALL" as const };

function grid(group: CaseGroupValue, rows: TestRow[], choice: GridChoice): GridScreen {
  return buildGrid({ group, rows, filter: ALL, choice, flashed: new Set() }, "ko");
}

const looks = (screen: GridScreen) =>
  screen.rows.map((row) =>
    row.cells.map((cell) => (cell.kind === "CASES" ? `${cell.color}${cell.mix ?? ""}` : cell.kind)),
  );

function twoAxes(): { group: CaseGroupValue; rows: TestRow[] } {
  const group = caseGroup(0, "T2", [["X", ["A", "B"]], ["Y", ["p", "q", "r"]]], 1);
  const values = [[0, 0], [0, 1], [1, 0], [1, 1], [1, 2]];
  const rows = values.map((value, index) =>
    caseRow(index, group, value, { status: value[0] === 1 && value[1] === 1 ? "FAIL" : "SUCCESS" }),
  );
  return { group, rows };
}

test("UT-95 a two axis grid shows failed, excluded and passed cells", () => {
  const { group, rows } = twoAxes();
  const screen = grid(group, rows, { rowAxis: 0, columnAxis: 1, fixed: [-1, -1] });
  assert.deepEqual(looks(screen), [["blue", "blue", "EXCLUDED"], ["blue", "red", "blue"]]);
  assert.equal(screen.corner, "X ↓ · Y →");
  assert.deepEqual(screen.fixed, []);
});

test("UT-95 a free third axis mixes cases in a cell and fixing it splits them", () => {
  const group = caseGroup(0, "T3", [["X", ["A", "B"]], ["Y", ["p", "q"]], ["Z", ["s", "t"]]]);
  const rows = [0, 1].flatMap((x) =>
    [0, 1].flatMap((y) =>
      [0, 1].map((z) => {
        const failed = x === 0 && y === 0 && z === 1;
        return caseRow(x * 4 + y * 2 + z, group, [x, y, z], { status: failed ? "FAIL" : "SUCCESS" });
      }),
    ),
  );
  const choice: GridChoice = { rowAxis: 0, columnAxis: 1, fixed: [-1, -1, -1] };
  assert.deepEqual(looks(grid(group, rows, choice)), [["red1/2", "blue2/2"], ["blue2/2", "blue2/2"]]);
  assert.deepEqual(looks(grid(group, rows, fixAxis(choice, 2, 0))), [["blue", "blue"], ["blue", "blue"]]);
  assert.deepEqual(chooseAxis(choice, "ROW", 1), { ...choice, rowAxis: 1, columnAxis: 0 });
  assert.deepEqual(chooseAxis(choice, "COLUMN", 2), { ...choice, columnAxis: 2 });
});

test("UT-95 pressing a cell shows its cases in the table, and one axis has no grid", async () => {
  const { group, rows } = twoAxes();
  const { viewer } = await openedViewer({ group, rows });
  groups.openGroup(viewer, "T2", "ALL");
  groups.setMode(viewer, "GRID");
  assert.notEqual(buildAppScreen(viewer).detail?.grid, null);
  groups.pickCell(viewer, 1, 1);
  const detail = buildAppScreen(viewer).detail;
  assert.equal(detail?.mode, "TABLE");
  assert.deepEqual(detail?.axes.map((axis) => axis.options.find((option) => option.isOn)?.label), ["B", "q"]);
  assert.deepEqual(detail?.rows.map((row) => row.axisValues.join(",")), ["B,q"]);

  const single = caseGroup(0, "T1", [["X", ["A", "B"]]]);
  const opened = await openedViewer({ group: single, rows: [caseRow(0, single, [0]), caseRow(1, single, [1])] });
  groups.openGroup(opened.viewer, "T1", "ALL");
  groups.setMode(opened.viewer, "GRID");
  const oneAxis = buildAppScreen(opened.viewer).detail;
  assert.deepEqual(oneAxis?.modes, []);
  assert.equal(oneAxis?.grid, null);
});
