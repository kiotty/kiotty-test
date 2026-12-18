import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { MAX_TEXT_LENGTH, readText } from "../src/core/json_reader.ts";
import {
  type Parsed,
  parseAddValue,
  parseFileGone,
  parseRunChanged,
  parseRunFailed,
  parseRunSnapshot,
  parseTree,
} from "../src/infra/ipc_parse.ts";

function readContract(name: string): unknown {
  const url = new URL(`../fixtures/ipc/${name}.json`, import.meta.url);
  return JSON.parse(readFileSync(url, "utf8"));
}

function assertKeepsEveryField<Value>(parsed: Parsed<Value>, raw: unknown): void {
  assert.ok(parsed.ok);
  assert.deepEqual(parsed.value, raw);
}

test("UT-56 contract files parse back to the same values", () => {
  const parsers: ReadonlyArray<[string, (value: unknown) => Parsed<unknown>]> = [
    ["tree", parseTree],
    ["run_snapshot", parseRunSnapshot],
    ["run_snapshot_kept", parseRunSnapshot],
    ["run_snapshot_cases", parseRunSnapshot],
    ["run_changed", parseRunChanged],
    ["run_failed", parseRunFailed],
    ["file_gone", parseFileGone],
  ];
  for (const [name, parse] of parsers) {
    const raw = readContract(name);
    assertKeepsEveryField(parse(raw), raw);
  }
  const added = readContract("add_result") as unknown[];
  for (const raw of added) {
    assertKeepsEveryField(parseAddValue(raw), raw);
  }
});

test("UT-56 a missing or unknown value is rejected", () => {
  const snapshot = readContract("run_snapshot") as Record<string, unknown>;
  assert.equal(parseRunSnapshot({ ...snapshot, summary: undefined }).ok, false);
  assert.equal(parseRunSnapshot({ ...snapshot, error: { code: "SOMETHING" } }).ok, false);
  assert.equal(parseTree(null).ok, false);
  assert.equal(parseTree([]).ok, false);
  assert.equal(parseFileGone({ location: 3 }).ok, false);
  const cases = readContract("run_snapshot_cases") as { caseGroups: Record<string, unknown>[] };
  const group = cases.caseGroups[0] ?? {};
  const noAxis = { ...cases, caseGroups: [{ ...group, axisNames: [], axisValues: [] }] };
  assert.equal(parseRunSnapshot(noAxis).ok, false);
  const fiveAxes = Array.from({ length: 5 }, () => "A");
  const tooMany = { ...cases, caseGroups: [{ ...group, axisNames: fiveAxes, axisValues: fiveAxes.map(() => ["V"]) }] };
  assert.equal(parseRunSnapshot(tooMany).ok, false);
});

test("UT-56 case groups, scenarios and NOT_APPLICABLE keep their shape (CR-017)", () => {
  const parsed = parseRunSnapshot(readContract("run_snapshot_cases"));
  assert.ok(parsed.ok);
  const snapshot = parsed.value;
  assert.deepEqual(snapshot.caseGroups.map((group) => group.id), ["FX_CASES_FILE", "FX_CASES_CODE"]);
  const row = snapshot.rows.find((candidate) => candidate.id === "FX_CASES_FILE[SMALL,READ]");
  assert.ok(row !== undefined);
  assert.deepEqual([row.caseGroup, row.axisValues], [0, [1, 0]]);
  assert.deepEqual(row.steps.map((step) => [step.scenario?.name, step.status]), [
    ["OpenFile", "SUCCESS"],
    ["WriteBlock", "NOT_APPLICABLE"],
    ["CloseFile", "SUCCESS"],
  ]);
  const plain = snapshot.rows.find((candidate) => candidate.id === "FX_CASES_PLAIN");
  assert.deepEqual([plain?.caseGroup, plain?.axisValues], [null, []]);
});

test("UT-56 readText handles the five inputs", () => {
  assert.equal(readText(""), "");
  const longest = "a".repeat(MAX_TEXT_LENGTH);
  assert.equal(readText(longest), longest);
  assert.throws(() => readText(longest + "a"));
  assert.equal(readText("a\u0000b"), "a\u0000b");
  assert.throws(() => readText("a\uD800b"));
});
