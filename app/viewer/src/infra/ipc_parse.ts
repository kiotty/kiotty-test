import {
  type Fields,
  JsonError,
  readChoice,
  readFields,
  readFlag,
  readInteger,
  readList,
  readOptional,
  readText,
} from "../core/json_reader.ts";
import {
  ADD_RESULTS,
  type AddValue,
  type CaseGroupValue,
  CRITERIA_STATUSES,
  COLUMN_NAMES,
  type ColumnsValue,
  type ColumnValue,
  CRITERIA_TYPES,
  type CriteriaRow,
  type DirectoryValue,
  ERROR_NAMES,
  type ErrorValue,
  FILE_STATES,
  FOLDINGS,
  type FileGone,
  type FileValue,
  type PreConditionRow,
  type RunChanged,
  type RunFailed,
  type RunSnapshot,
  type ScenarioValue,
  SETTINGS_KINDS,
  STEP_STATUSES,
  type StepRow,
  type SummaryValue,
  TEST_KINDS,
  TEST_STATUSES,
  type TestRow,
  type Tree,
} from "./ipc_values.ts";

export type Parsed<Value> = { readonly ok: true; readonly value: Value } | { readonly ok: false };

function parseWith<Value>(value: unknown, read: (fields: Fields) => Value): Parsed<Value> {
  try {
    return { ok: true, value: read(readFields(value)) };
  } catch (error) {
    if (error instanceof JsonError) {
      return { ok: false };
    }
    throw error;
  }
}

function readError(value: unknown): ErrorValue {
  const fields = readFields(value);
  const offset = readOptional(fields.offset, readInteger);
  const version = readOptional(fields.version, readInteger);
  return {
    code: readChoice(fields.code, ERROR_NAMES),
    ...(offset === null ? {} : { offset }),
    ...(version === null ? {} : { version }),
  };
}

function readFile(value: unknown): FileValue {
  const fields = readFields(value);
  return {
    location: readText(fields.location),
    name: readText(fields.name),
    size: readInteger(fields.size),
    modifiedMilliseconds: readInteger(fields.modifiedMilliseconds),
    state: readChoice(fields.state, FILE_STATES),
  };
}

function readDirectory(value: unknown): DirectoryValue {
  const fields = readFields(value);
  return {
    location: readText(fields.location),
    displayName: readText(fields.displayName),
    isExpanded: readFlag(fields.isExpanded),
    error: readOptional(fields.error, readError),
    files: readList(fields.files, readFile),
  };
}

function readSummary(value: unknown): SummaryValue {
  const fields = readFields(value);
  return {
    total: readInteger(fields.total),
    passed: readInteger(fields.passed),
    failed: readInteger(fields.failed),
    running: readInteger(fields.running),
    notRun: readInteger(fields.notRun),
    startedAtMilliseconds: readOptional(fields.startedAtMilliseconds, readInteger),
    isEnded: readFlag(fields.isEnded),
    state: readChoice(fields.state, FILE_STATES),
  };
}

function readNumber(value: unknown): number[] {
  return readList(value, readInteger);
}

function readScenario(value: unknown): ScenarioValue {
  const fields = readFields(value);
  return {
    number: readInteger(fields.number),
    name: readText(fields.name),
    line: readInteger(fields.line),
    callLine: readInteger(fields.callLine),
    status: readChoice(fields.status, STEP_STATUSES),
  };
}

function readCaseGroup(value: unknown): CaseGroupValue {
  const fields = readFields(value);
  const axisNames = readList(fields.axisNames, readText);
  const axisValues = readList(fields.axisValues, (axis) => readList(axis, readText));
  if (axisNames.length < 1 || axisNames.length > 4 || axisValues.length !== axisNames.length) {
    throw new JsonError();
  }
  return {
    index: readInteger(fields.index),
    id: readText(fields.id),
    summary: readText(fields.summary),
    file: readText(fields.file),
    line: readInteger(fields.line),
    axisNames,
    axisValues,
    firstTest: readInteger(fields.firstTest),
    caseCount: readInteger(fields.caseCount),
    excludedCount: readInteger(fields.excludedCount),
  };
}

function readPreCondition(value: unknown): PreConditionRow {
  const fields = readFields(value);
  return {
    number: readNumber(fields.number),
    targetId: readText(fields.targetId),
    status: readChoice(fields.status, CRITERIA_STATUSES),
    scenario: readOptional(fields.scenario, readScenario),
  };
}

function readStep(value: unknown): StepRow {
  const fields = readFields(value);
  return {
    number: readNumber(fields.number),
    description: readText(fields.description),
    line: readInteger(fields.line),
    status: readChoice(fields.status, STEP_STATUSES),
    scenario: readOptional(fields.scenario, readScenario),
  };
}

function readCriteria(value: unknown): CriteriaRow {
  const fields = readFields(value);
  return {
    number: readNumber(fields.number),
    description: readText(fields.description),
    line: readInteger(fields.line),
    type: readChoice(fields.type, CRITERIA_TYPES),
    status: readChoice(fields.status, CRITERIA_STATUSES),
    actual: readText(fields.actual),
    expected: readText(fields.expected),
    expected2: readText(fields.expected2),
    delta: readText(fields.delta),
    scenario: readOptional(fields.scenario, readScenario),
  };
}

function readRow(value: unknown): TestRow {
  const fields = readFields(value);
  return {
    index: readInteger(fields.index),
    id: readText(fields.id),
    summary: readText(fields.summary),
    kind: readChoice(fields.kind, TEST_KINDS),
    suites: readList(fields.suites, readText),
    status: readChoice(fields.status, TEST_STATUSES),
    file: readText(fields.file),
    line: readInteger(fields.line),
    caseGroup: readOptional(fields.caseGroup, readInteger),
    axisValues: readList(fields.axisValues, readInteger),
    preConditions: readList(fields.preConditions, readPreCondition),
    steps: readList(fields.steps, readStep),
    criteria: readList(fields.criteria, readCriteria),
  };
}

export function parseTree(value: unknown): Parsed<Tree> {
  return parseWith(value, (fields) => ({
    directories: readList(fields.directories, readDirectory),
  }));
}

export function parseAddValue(value: unknown): Parsed<AddValue> {
  return parseWith(value, (fields) => {
    const index = readOptional(fields.index, readInteger);
    const result = readChoice(fields.result, ADD_RESULTS);
    return index === null ? { result } : { result, index };
  });
}

export function parseRunSnapshot(value: unknown): Parsed<RunSnapshot> {
  return parseWith(value, (fields) => ({
    location: readText(fields.location),
    caseGroups: readList(fields.caseGroups, readCaseGroup),
    rows: readList(fields.rows, readRow),
    summary: readSummary(fields.summary),
    error: readOptional(fields.error, readError),
  }));
}

export function parseRunChanged(value: unknown): Parsed<RunChanged> {
  return parseWith(value, (fields) => ({
    location: readText(fields.location),
    caseGroups: readList(fields.caseGroups, readCaseGroup),
    rows: readList(fields.rows, readRow),
    summary: readSummary(fields.summary),
  }));
}

export function parseRunFailed(value: unknown): Parsed<RunFailed> {
  return parseWith(value, (fields) => ({
    location: readText(fields.location),
    error: readError(fields.error),
  }));
}

export function parseFileGone(value: unknown): Parsed<FileGone> {
  return parseWith(value, (fields) => ({ location: readText(fields.location) }));
}

export function parseErrorValue(value: unknown): Parsed<ErrorValue> {
  return parseWith(value, () => readError(value));
}

function readColumn(value: unknown): ColumnValue {
  const fields = readFields(value);
  return {
    column: readChoice(fields.column, COLUMN_NAMES),
    folding: readChoice(fields.folding, FOLDINGS),
  };
}

export function parseColumnsValue(value: unknown): Parsed<ColumnsValue> {
  return parseWith(value, (fields) => ({
    columns: readList(fields.columns, readColumn),
    place: readChoice(fields.place, SETTINGS_KINDS),
  }));
}
