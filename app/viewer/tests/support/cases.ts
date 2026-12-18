import type {
  CaseGroupValue,
  RunSnapshot,
  ScenarioValue,
  StepRow,
  TestRow,
  TestStatus,
} from "../../src/infra/ipc_values.ts";
import type { Run } from "../../src/presentation/viewModel/table_view_model.ts";
import { testRow } from "./rows.ts";

export function caseGroup(
  index: number,
  id: string,
  axes: ReadonlyArray<readonly [string, readonly string[]]>,
  excludedCount = 0,
): CaseGroupValue {
  const combinations = axes.reduce((product, [, values]) => product * values.length, 1);
  return {
    index,
    id,
    summary: `${id} summary`,
    file: "sample.cpp",
    line: 10,
    axisNames: axes.map(([name]) => name),
    axisValues: axes.map(([, values]) => values),
    firstTest: 0,
    caseCount: combinations - excludedCount,
    excludedCount,
  };
}

export function scenario(number: number, name: string, status: StepRow["status"]): ScenarioValue {
  return { number, name, line: 1, callLine: 2, status };
}

export interface CaseOptions {
  readonly status?: TestStatus;
  readonly suites?: string[];
  readonly steps?: StepRow[];
}

export function caseRow(index: number, group: CaseGroupValue, values: number[], options: CaseOptions = {}): TestRow {
  const names = values.map((value, axis) => group.axisValues[axis]?.[value] ?? "?").join(",");
  return {
    ...testRow(index, `${group.id}[${names}]`, group.summary, options.suites ?? []),
    status: options.status ?? "SUCCESS",
    caseGroup: group.index,
    axisValues: values,
    steps: options.steps ?? [],
  };
}

export function step(number: number[], scenarioValue: ScenarioValue | null): StepRow {
  const status = scenarioValue?.status ?? "SUCCESS";
  return { number, description: `step ${number.join(".")}`, line: 3, status, scenario: scenarioValue };
}

/** Steps of a case that runs scenario 1 and, when it writes, scenario 2. */
export function scenarioSteps(writes: boolean, failed = false): StepRow[] {
  const first = scenario(1, "Open", failed ? "FAIL" : "SUCCESS");
  const notWritten = failed ? "TO_DO" : "NOT_APPLICABLE";
  const second = scenario(2, "Write", writes && !failed ? "SUCCESS" : writes ? "TO_DO" : notWritten);
  return [step([1, 1], first), step([2, 1], second)];
}

export function runOf(groups: readonly CaseGroupValue[], rows: readonly TestRow[]): Run {
  return { caseGroups: groups, rows, summary: null, error: null, isGone: false, flashed: new Set(), generation: 1 };
}

export function snapshotOf(location: string, groups: readonly CaseGroupValue[], rows: readonly TestRow[]): RunSnapshot {
  const count = (status: TestStatus) => rows.filter((row) => row.status === status).length;
  const summary = {
    total: rows.length,
    passed: count("SUCCESS"),
    failed: count("FAIL"),
    running: count("RUNNING"),
    notRun: count("NOT_RUN"),
    startedAtMilliseconds: 0,
    isEnded: true,
    state: "HAS_FAILURE" as const,
  };
  return { location, caseGroups: groups, rows, summary, error: null };
}

/** X {A, B} × Y {p, q, r} with [A,r] and [B,r] excluded: [B,q] fails, [A,p] is in suite S1. */
export function twoAxisRows(): { group: CaseGroupValue; rows: TestRow[] } {
  const group = caseGroup(0, "T2", [["X", ["A", "B"]], ["Y", ["p", "q", "r"]]], 2);
  const rows = [
    { ...testRow(0, "T1", "plain test", []), status: "SUCCESS" as const },
    caseRow(1, group, [0, 0], { suites: ["S1"], steps: scenarioSteps(true) }),
    caseRow(2, group, [0, 1], { steps: scenarioSteps(false) }),
    caseRow(3, group, [1, 0], { steps: scenarioSteps(true) }),
    caseRow(4, group, [1, 1], { status: "FAIL", steps: scenarioSteps(false, true) }),
    { ...testRow(5, "T3", "after", []), status: "SUCCESS" as const },
  ];
  return { group, rows };
}
