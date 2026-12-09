import assert from "node:assert/strict";
import { test } from "node:test";
import { format } from "../src/core/format.ts";

test("format replaces numbered placeholders", () => {
  assert.equal(format("{0}/{1}", ["3", "6"]), "3/6");
  assert.equal(format("{1}{0}", ["a", "b"]), "ba");
  assert.equal(format("plain", []), "plain");
});
