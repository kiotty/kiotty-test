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
});

test("UT-56 readText handles the five inputs", () => {
  assert.equal(readText(""), "");
  const longest = "a".repeat(MAX_TEXT_LENGTH);
  assert.equal(readText(longest), longest);
  assert.throws(() => readText(longest + "a"));
  assert.equal(readText("a\u0000b"), "a\u0000b");
  assert.throws(() => readText("a\uD800b"));
});
