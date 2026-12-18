import assert from "node:assert/strict";
import { test } from "node:test";
import { parseRunChanged, parseRunSnapshot } from "../src/infra/ipc_parse.ts";
import type { RunChanged, RunSnapshot } from "../src/infra/ipc_values.ts";
import {
  buildTable,
  type RowScreen,
  type TableScreen,
  TableViewModel,
} from "../src/presentation/viewModel/table_view_model.ts";
import { readContract } from "./support/contract.ts";

const NO_FILTER = { query: "", suites: new Set<string>(), status: "ALL" as const };
const CLOSED = { isOpen: false, search: "" };

function contract<Value>(name: string, parse: (raw: unknown) => { ok: boolean }): Value {
  const parsed = parse(readContract(name)) as { ok: true; value: Value };
  assert.ok(parsed.ok);
  return parsed.value;
}

function prepared(): { table: TableViewModel; snapshot: RunSnapshot } {
  const snapshot = contract<RunSnapshot>("run_snapshot", parseRunSnapshot);
  const table = new TableViewModel();
  table.applySnapshot(snapshot);
  return { table, snapshot };
}

function screenOf(table: TableViewModel, location: string): TableScreen {
  const run = table.runOf(location);
  assert.ok(run !== null);
  return buildTable({ run, filter: NO_FILTER, menu: CLOSED, columns: [] }, "ko");
}

function tests(screen: TableScreen): readonly RowScreen[] {
  return screen.rows.filter((row): row is RowScreen => row.kind === "TEST");
}

function valueOf(screen: TableScreen, id: string): string | null {
  const row = tests(screen).find((candidate) => candidate.id === id);
  return row?.criteria.find((line) => line.value !== null)?.value ?? null;
}

test("UT-58 summary numbers follow the run summary", () => {
  const { table, snapshot } = prepared();
  const values = screenOf(table, snapshot.location).summary.map((item) => item.value);
  const { total, passed, failed, running, notRun } = snapshot.summary;
  assert.deepEqual(values, [total, passed, failed, running, notRun].map(String));
});

test("UT-58 failed criteria get a value sentence for all fourteen types", () => {
  const { table, snapshot } = prepared();
  const screen = screenOf(table, snapshot.location);
  assert.equal(valueOf(screen, "FX_FAIL_EQUAL"), "기대 4 · 실제 3");
  assert.equal(valueOf(screen, "FX_FAIL_CLOSED"), "범위 1~3 · 실제 5");
  assert.equal(valueOf(screen, "FX_FAIL_NEAR"), "기대 1 ± 0.25 · 실제 1.5");
  assert.equal(valueOf(screen, "FX_FAIL_TRUE"), "기대 참 · 실제 거짓");
  const failed = snapshot.rows.flatMap((row) => row.criteria).filter((c) => c.status === "FAIL");
  assert.equal(new Set(failed.map((criteria) => criteria.type)).size, 14);
  const lines = screen.rows.flatMap((row) => row.criteria).filter((line) => line.color === "red");
  assert.equal(lines.length, failed.length);
  assert.ok(lines.every((line) => line.value !== null && !line.value.includes("{")));
});

test("UT-58 a passed criteria shows its kept values in the success color", () => {
  const kept = contract<RunSnapshot>("run_snapshot_kept", parseRunSnapshot);
  const table = new TableViewModel();
  table.applySnapshot(kept);
  const screen = screenOf(table, kept.location);
  const passed = tests(screen).find((row) => row.id === "FX_KEPT_PASS")?.criteria[0];
  assert.equal(passed?.value, "기대 ≤ 20 · 실제 12");
  assert.equal(passed?.color, "blue");
  assert.equal(valueOf(screen, "FX_KEPT_FAIL"), "기대 4 · 실제 3");
  const { table: failedTable, snapshot } = prepared();
  const failedScreen = screenOf(failedTable, snapshot.location);
  const passedLines = failedScreen.rows.flatMap((row) => row.criteria).filter((line) => line.color === "blue");
  assert.ok(passedLines.length > 0 && passedLines.every((line) => line.value === null));
});

test("UT-58 post condition rows carry the post mark", () => {
  const { table, snapshot } = prepared();
  const rows = tests(screenOf(table, snapshot.location));
  const marked = rows.filter((row) => row.postText !== null);
  assert.deepEqual(marked.map((row) => row.postText), ["후행"]);
  const kinds = snapshot.rows.filter((row) => row.kind === "POST_CONDITION");
  assert.deepEqual(marked.map((row) => row.index), kinds.map((row) => row.index));
});

test("UT-58 only the changed rows are flashed after run_changed", () => {
  const snapshot = contract<RunSnapshot>("run_snapshot_cases", parseRunSnapshot);
  const table = new TableViewModel();
  table.applySnapshot(snapshot);
  assert.ok(screenOf(table, snapshot.location).rows.every((row) => !row.isFlashed));
  const changed = contract<RunChanged>("run_changed", parseRunChanged);
  table.applyChanged(changed);
  const flashed = screenOf(table, snapshot.location).rows.filter((row) => row.isFlashed);
  // Both changed rows are cases of FX_CASES_FILE, so its one group row flashes.
  assert.deepEqual(flashed.map((row) => row.kind), ["GROUP"]);
  assert.equal(flashed[0]?.index, changed.rows[0]?.index);
});

test("UT-58 a run_changed with every row replaces the rows and clears the old error", () => {
  const { table, snapshot } = prepared();
  const error = { code: "CORRUPTED_RECORD" as const, offset: 9 };
  table.applyFailed({ location: snapshot.location, error });
  assert.notEqual(table.runOf(snapshot.location)?.error, null);
  const rows = snapshot.rows.map((row) => ({ ...row, status: "NOT_RUN" as const }));
  const caseGroups = snapshot.caseGroups;
  table.applyChanged({ location: snapshot.location, caseGroups, rows, summary: snapshot.summary });
  const run = table.runOf(snapshot.location);
  assert.equal(run?.error, null);
  assert.ok(run?.rows.every((row) => row.status === "NOT_RUN"));
  assert.ok(screenOf(table, snapshot.location).rows.every((row) => row.suites !== undefined));
});
