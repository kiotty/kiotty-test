import type { Key, Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type { CaseGroupValue, TestRow, TestStatus } from "../../infra/ipc_values.ts";
import type { Filter, StatusChoice } from "./filter_view_model.ts";
import type { Color } from "./look.ts";
import { type Line, preConditionLines, scenarioHeader, TEST_COLORS } from "./row_lines.ts";

// CR-017 (DSN-69, UI-713): the cases of one KT_TEST_CASES table shown as one row of the original table.

export interface Tally {
  readonly status: TestStatus;
  readonly color: Color;
  readonly label: string;
  readonly count: number;
}

export interface GroupRowScreen {
  readonly kind: "GROUP";
  readonly index: number;
  readonly groupId: string;
  readonly color: Color;
  readonly axesText: string;
  readonly summary: string;
  readonly suites: readonly { readonly name: string; readonly isOn: boolean }[];
  readonly preConditions: readonly Line[];
  readonly steps: readonly Line[];
  readonly criteria: readonly Line[];
  readonly tallies: readonly Tally[];
  readonly openText: string;
  readonly isFlashed: boolean;
}

export const TALLY_KEYS: ReadonlyArray<readonly [TestStatus, Key]> = [
  ["SUCCESS", "SUMMARY_PASSED"],
  ["FAIL", "SUMMARY_FAILED"],
  ["RUNNING", "SUMMARY_RUNNING"],
  ["NOT_RUN", "SUMMARY_NOT_RUN"],
];

/** Worst state of cases (UI-713): failed, then running or passed mixed with not run, then all passed. */
export function worstColor(rows: readonly TestRow[]): Color {
  const has = (status: TestStatus) => rows.some((row) => row.status === status);
  if (has("FAIL")) {
    return "red";
  }
  if (has("RUNNING") || (has("SUCCESS") && has("NOT_RUN"))) {
    return "black";
  }
  return has("SUCCESS") ? "blue" : "gray";
}

export function caseName(group: CaseGroupValue, row: TestRow): string {
  return row.axisValues.map((value, axis) => group.axisValues[axis]?.[value] ?? "").join(",");
}

export function findGroup(groups: readonly CaseGroupValue[], id: string): CaseGroupValue | null {
  return groups.find((group) => group.id === id) ?? null;
}

export function casesOf(rows: readonly TestRow[], group: CaseGroupValue): readonly TestRow[] {
  return rows.filter((row) => row.caseGroup === group.index);
}

export function axesText(group: CaseGroupValue, language: Language): string {
  const axes = group.axisNames.map((name, axis) => {
    const count = String(group.axisValues[axis]?.length ?? 0);
    return lookupText("GROUP_AXIS", language, [name, count]);
  });
  const excluded = String(group.excludedCount);
  const tail = group.excludedCount > 0 ? lookupText("GROUP_EXCLUDED", language, [excluded]) : "";
  return axes.join(" × ") + tail;
}

export function talliesOf(cases: readonly TestRow[], language: Language): readonly Tally[] {
  return TALLY_KEYS.map(([status, key]) => ({
    status,
    color: TEST_COLORS[status],
    label: lookupText(key, language),
    count: cases.filter((row) => row.status === status).length,
  }));
}

interface ScenarioUse {
  readonly number: number;
  readonly name: string;
  readonly used: Set<number>;
}

function plainLine(text: string): Line {
  return { color: "gray", text, target: null, depth: 0, value: null, isHeader: false, note: null };
}

// One header per scenario call; n/N = cases where the call applies / shown cases (UI-713).
function scenarioLines(cases: readonly TestRow[], language: Language): readonly Line[] {
  const uses = new Map<string, ScenarioUse>();
  for (const row of cases) {
    for (const scenario of row.steps.flatMap((step) => step.scenario ?? [])) {
      const key = `${scenario.number}\u0000${scenario.name}`;
      const use = uses.get(key) ?? { ...scenario, used: new Set<number>() };
      if (scenario.status !== "NOT_APPLICABLE") {
        use.used.add(row.index);
      }
      uses.set(key, use);
    }
  }
  const lines: Line[] = [...uses.values()].map((use) => {
    const scenario = { number: use.number, name: use.name, line: 0, callLine: 0, status: "TO_DO" as const };
    return scenarioHeader(scenario, `${use.used.size}/${cases.length}`);
  });
  const outside = cases[0]?.steps.filter((step) => step.scenario === null).length ?? 0;
  if (outside > 0) {
    lines.push(plainLine(lookupText("GROUP_OUTSIDE_STEPS", language, [String(outside)])));
  }
  return lines;
}

function criteriaCount(cases: readonly TestRow[]): number {
  return new Set(cases.flatMap((row) => row.criteria.map((criteria) => criteria.number.join(".")))).size;
}

function scenarioCount(cases: readonly TestRow[]): number {
  const names = cases.flatMap((row) => row.steps.flatMap((step) => step.scenario ?? []));
  return new Set(names.map((scenario) => `${scenario.number} ${scenario.name}`)).size;
}

function countLine(cases: readonly TestRow[], language: Language): Line {
  const args = [String(scenarioCount(cases)), String(criteriaCount(cases))];
  return plainLine(lookupText("GROUP_COUNTS", language, args));
}

export interface GroupRowInput {
  readonly group: CaseGroupValue;
  readonly cases: readonly TestRow[];
  readonly allRows: readonly TestRow[];
  readonly filter: Filter;
  readonly flashed: ReadonlySet<number>;
}

export function groupRowScreen(input: GroupRowInput, language: Language): GroupRowScreen {
  const { group, cases, filter } = input;
  const suites = [...new Set(cases.flatMap((row) => row.suites))].sort();
  const first = cases[0];
  return {
    kind: "GROUP",
    index: first?.index ?? group.firstTest,
    groupId: group.id,
    color: worstColor(cases),
    axesText: axesText(group, language),
    summary: group.summary,
    suites: suites.map((name) => ({ name, isOn: filter.suites.has(name) })),
    preConditions: first === undefined ? [] : preConditionLines(first, input.allRows),
    steps: scenarioLines(cases, language),
    criteria: [countLine(cases, language)],
    tallies: talliesOf(cases, language).filter((tally) => tally.count > 0),
    openText: lookupText("GROUP_OPEN", language),
    isFlashed: cases.some((row) => input.flashed.has(row.index)),
  };
}

export type Arranged =
  | { readonly kind: "TEST"; readonly row: TestRow }
  | { readonly kind: "GROUP"; readonly group: CaseGroupValue; readonly cases: readonly TestRow[] };

/** Puts each group at the place of its first shown case; a group with no shown case disappears. */
export function arrangeRows(
  shown: readonly TestRow[],
  groups: readonly CaseGroupValue[],
): readonly Arranged[] {
  const byGroup = new Map<number, TestRow[]>();
  for (const row of shown) {
    if (row.caseGroup !== null) {
      byGroup.set(row.caseGroup, [...(byGroup.get(row.caseGroup) ?? []), row]);
    }
  }
  const arranged: Arranged[] = [];
  const placed = new Set<number>();
  for (const row of shown) {
    const group = row.caseGroup === null ? undefined : groups[row.caseGroup];
    if (row.caseGroup === null || group === undefined) {
      arranged.push({ kind: "TEST", row });
    } else if (!placed.has(row.caseGroup)) {
      placed.add(row.caseGroup);
      arranged.push({ kind: "GROUP", group, cases: byGroup.get(row.caseGroup) ?? [] });
    }
  }
  return arranged;
}

export function statusOn(status: StatusChoice, row: TestRow): boolean {
  return status === "ALL" || row.status === status;
}
