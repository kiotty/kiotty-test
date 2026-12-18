import type { Key, Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type {
  CriteriaRow,
  CriteriaStatus,
  CriteriaType,
  ScenarioValue,
  StepRow,
  StepStatus,
  TestRow,
  TestStatus,
} from "../../infra/ipc_values.ts";
import type { Color } from "./look.ts";

export const TEST_COLORS: Readonly<Record<TestStatus, Color>> = {
  NOT_RUN: "gray",
  RUNNING: "black",
  SUCCESS: "blue",
  FAIL: "red",
};

const STEP_COLORS: Readonly<Record<StepStatus, Color>> = {
  TO_DO: "gray",
  DOING: "black",
  SUCCESS: "blue",
  FAIL: "red",
  NOT_APPLICABLE: "na",
};

const CRITERIA_COLORS: Readonly<Record<CriteriaStatus, Color>> = {
  PENDING: "gray",
  SUCCESS: "blue",
  FAIL: "red",
  NOT_APPLICABLE: "na",
};

type Shape = "BOOLEAN" | "ONE" | "RANGE" | "NEAR";

const VALUE_FORMS: Readonly<Record<CriteriaType, readonly [Key, Shape]>> = {
  IS_TRUE: ["VALUE_EXPECTED", "BOOLEAN"],
  IS_FALSE: ["VALUE_EXPECTED", "BOOLEAN"],
  IS_EQUAL: ["VALUE_EXPECTED", "ONE"],
  IS_NOT_EQUAL: ["VALUE_NOT_EQUAL", "ONE"],
  IS_LARGER_THAN: ["VALUE_LARGER_THAN", "ONE"],
  IS_SMALLER_THAN: ["VALUE_SMALLER_THAN", "ONE"],
  IS_NO_LESS_THAN: ["VALUE_NO_LESS_THAN", "ONE"],
  IS_NO_MORE_THAN: ["VALUE_NO_MORE_THAN", "ONE"],
  IN_OPEN_RANGE: ["VALUE_OPEN_RANGE", "RANGE"],
  IN_CLOSED_RANGE: ["VALUE_CLOSED_RANGE", "RANGE"],
  IN_HALF_OPEN_RANGE: ["VALUE_HALF_OPEN_RANGE", "RANGE"],
  IN_HALF_CLOSED_RANGE: ["VALUE_HALF_CLOSED_RANGE", "RANGE"],
  IS_NEAR: ["VALUE_NEAR", "NEAR"],
  IS_STRICTLY_NEAR: ["VALUE_STRICTLY_NEAR", "NEAR"],
};

export interface Line {
  readonly color: Color;
  readonly text: string;
  readonly target: string | null;
  readonly depth: number;
  readonly value: string | null;
  // CR-017: a scenario header line, and the "used by n/N cases" note of a case group row.
  readonly isHeader: boolean;
  readonly note: string | null;
}

const PLAIN = { isHeader: false, note: null } as const;

function word(text: string, language: Language): string {
  const words: Readonly<Record<string, Key>> = { true: "WORD_TRUE", false: "WORD_FALSE" };
  const key = words[text];
  return key === undefined ? text : lookupText(key, language);
}

function valueArgs(criteria: CriteriaRow, shape: Shape, language: Language): readonly string[] {
  const { expected, expected2, delta, actual } = criteria;
  switch (shape) {
    case "BOOLEAN":
      return [word(expected, language), word(actual, language)];
    case "ONE":
      return [expected, actual];
    case "RANGE":
      return [expected, expected2, actual];
    case "NEAR":
      return [expected, delta, actual];
  }
}

export function valueText(criteria: CriteriaRow, language: Language): string {
  const [key, shape] = VALUE_FORMS[criteria.type];
  return lookupText(key, language, valueArgs(criteria, shape, language));
}

function numbered(number: readonly number[]): string {
  const text = number.join(".");
  return number.length === 1 ? `${text}.` : text;
}

export function stepLine(step: StepRow): Line {
  const text = `${numbered(step.number)} ${step.description}`;
  const depth = step.number.length - 1;
  return { color: STEP_COLORS[step.status], text, target: null, depth, value: null, ...PLAIN };
}

// A failed criteria always has values. A passed one has them only in a file written with --keep-values (CR-012);
// the line color (success or failure) also colors the value.
function hasValues(criteria: CriteriaRow): boolean {
  const { actual, expected, expected2, delta } = criteria;
  return [actual, expected, expected2, delta].some((value) => value.length > 0);
}

export function criteriaLine(criteria: CriteriaRow, language: Language): Line {
  const isShown = criteria.status === "FAIL" || (criteria.status === "SUCCESS" && hasValues(criteria));
  const value = isShown ? valueText(criteria, language) : null;
  const text = `${numbered(criteria.number)} ${criteria.description}`;
  const depth = criteria.scenario === null ? 0 : 1;
  return { color: CRITERIA_COLORS[criteria.status], text, target: null, depth, value, ...PLAIN };
}

export function preConditionLines(row: TestRow, rows: readonly TestRow[]): readonly Line[] {
  return row.preConditions.map((pre, at) => {
    const target = rows.find((other) => other.id === pre.targetId && other.kind === "TEST");
    const text = `${at + 1}. ${target?.summary ?? ""}`;
    const color = CRITERIA_COLORS[pre.status];
    return { color, text, target: pre.targetId, depth: 0, value: null, ...PLAIN };
  });
}

export function scenarioHeader(scenario: ScenarioValue, note: string | null = null): Line {
  const text = `${scenario.number} ${scenario.name}`;
  const color = STEP_COLORS[scenario.status];
  return { color, text, target: null, depth: 0, value: null, isHeader: true, note };
}

interface InScenario {
  readonly scenario: ScenarioValue | null;
}

// CR-017 (UI-714): lines of one scenario call go under one header line; a hidden "not applicable" line also
// hides a header that has no line left.
function withScenarios<Item extends InScenario>(
  items: readonly Item[],
  toLine: (item: Item) => Line,
  hideNotApplicable: boolean,
): readonly Line[] {
  const lines: Line[] = [];
  let current: number | null = null;
  for (const item of items) {
    const line = toLine(item);
    if (hideNotApplicable && line.color === "na") {
      continue;
    }
    const number = item.scenario?.number ?? null;
    if (item.scenario !== null && number !== current) {
      lines.push(scenarioHeader(item.scenario));
    }
    current = number;
    lines.push(line);
  }
  return lines;
}

export function stepLines(row: TestRow, hideNotApplicable = false): readonly Line[] {
  return withScenarios(row.steps, stepLine, hideNotApplicable);
}

export function criteriaLines(
  row: TestRow,
  language: Language,
  hideNotApplicable = false,
): readonly Line[] {
  const toLine = (criteria: CriteriaRow) => criteriaLine(criteria, language);
  return withScenarios(row.criteria, toLine, hideNotApplicable);
}
