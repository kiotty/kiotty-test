import type { TestRow } from "../../src/infra/ipc_values.ts";

export function testRow(index: number, id: string, summary: string, suites: string[]): TestRow {
  return {
    index,
    id,
    summary,
    kind: "TEST",
    suites,
    status: "NOT_RUN",
    file: "sample.cpp",
    line: index + 1,
    caseGroup: null,
    axisValues: [],
    preConditions: [],
    steps: [],
    criteria: [],
  };
}
