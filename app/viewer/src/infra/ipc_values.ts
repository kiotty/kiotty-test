export const FILE_STATES = ["RUNNING", "HAS_FAILURE", "ALL_PASSED", "UNKNOWN"] as const;
export const ERROR_NAMES = [
  "NOT_TEST_FILE",
  "UNSUPPORTED_VERSION",
  "CORRUPTED_RECORD",
  "DIRECTORY_NOT_FOUND",
  "ACCESS_DENIED",
  "FILE_NOT_FOUND",
  "FILE_IN_USE",
  "IO_FAILED",
  "TOO_MANY_DIRECTORIES",
  "BROKEN_SETTINGS",
] as const;
export const TEST_KINDS = ["TEST", "POST_CONDITION"] as const;
export const TEST_STATUSES = ["NOT_RUN", "RUNNING", "SUCCESS", "FAIL"] as const;
export const STEP_STATUSES = ["TO_DO", "DOING", "SUCCESS", "FAIL", "NOT_APPLICABLE"] as const;
export const CRITERIA_STATUSES = ["PENDING", "SUCCESS", "FAIL", "NOT_APPLICABLE"] as const;
export const CRITERIA_TYPES = [
  "IS_TRUE",
  "IS_FALSE",
  "IS_EQUAL",
  "IS_NOT_EQUAL",
  "IS_LARGER_THAN",
  "IS_SMALLER_THAN",
  "IS_NO_LESS_THAN",
  "IS_NO_MORE_THAN",
  "IN_OPEN_RANGE",
  "IN_CLOSED_RANGE",
  "IN_HALF_OPEN_RANGE",
  "IN_HALF_CLOSED_RANGE",
  "IS_NEAR",
  "IS_STRICTLY_NEAR",
] as const;
export const ADD_RESULTS = ["ADDED", "DUPLICATE", "CANCELLED"] as const;
export const COLUMN_NAMES = ["SUMMARY", "SUITES", "PRE_CONDITIONS", "STEPS", "CRITERIA"] as const;
export const FOLDINGS = ["SHOWN", "FOLDED"] as const;
export const SETTINGS_KINDS = ["BESIDE_APP", "APP_DATA"] as const;

export type FileState = (typeof FILE_STATES)[number];
export type ErrorName = (typeof ERROR_NAMES)[number];
export type TestKind = (typeof TEST_KINDS)[number];
export type TestStatus = (typeof TEST_STATUSES)[number];
export type StepStatus = (typeof STEP_STATUSES)[number];
export type CriteriaStatus = (typeof CRITERIA_STATUSES)[number];
export type CriteriaType = (typeof CRITERIA_TYPES)[number];
export type AddResultName = (typeof ADD_RESULTS)[number];

export interface ErrorValue {
  readonly code: ErrorName;
  readonly offset?: number;
  readonly version?: number;
}

export interface FileValue {
  readonly location: string;
  readonly name: string;
  readonly size: number;
  readonly modifiedMilliseconds: number;
  readonly state: FileState;
}

export interface DirectoryValue {
  readonly location: string;
  readonly displayName: string;
  readonly isExpanded: boolean;
  readonly error: ErrorValue | null;
  readonly files: readonly FileValue[];
}

export interface Tree {
  readonly directories: readonly DirectoryValue[];
}

export interface AddValue {
  readonly result: AddResultName;
  readonly index?: number;
}

export interface SummaryValue {
  readonly total: number;
  readonly passed: number;
  readonly failed: number;
  readonly running: number;
  readonly notRun: number;
  readonly startedAtMilliseconds: number | null;
  readonly isEnded: boolean;
  readonly state: FileState;
}

/** CR-017: the scenario call a line belongs to (DSN-58). */
export interface ScenarioValue {
  readonly number: number;
  readonly name: string;
  readonly line: number;
  readonly callLine: number;
  readonly status: StepStatus;
}

/** CR-017: one KT_TEST_CASES table; its cases are rows whose caseGroup is this index (DSN-58). */
export interface CaseGroupValue {
  readonly index: number;
  readonly id: string;
  readonly summary: string;
  readonly file: string;
  readonly line: number;
  readonly axisNames: readonly string[];
  readonly axisValues: readonly (readonly string[])[];
  readonly firstTest: number;
  readonly caseCount: number;
  readonly excludedCount: number;
}

export interface PreConditionRow {
  readonly number: readonly number[];
  readonly targetId: string;
  readonly status: CriteriaStatus;
  readonly scenario: ScenarioValue | null;
}

export interface StepRow {
  readonly number: readonly number[];
  readonly description: string;
  readonly line: number;
  readonly status: StepStatus;
  readonly scenario: ScenarioValue | null;
}

export interface CriteriaRow {
  readonly number: readonly number[];
  readonly description: string;
  readonly line: number;
  readonly type: CriteriaType;
  readonly status: CriteriaStatus;
  readonly actual: string;
  readonly expected: string;
  readonly expected2: string;
  readonly delta: string;
  readonly scenario: ScenarioValue | null;
}

export interface TestRow {
  readonly index: number;
  readonly id: string;
  readonly summary: string;
  readonly kind: TestKind;
  readonly suites: readonly string[];
  readonly status: TestStatus;
  readonly file: string;
  readonly line: number;
  readonly caseGroup: number | null;
  readonly axisValues: readonly number[];
  readonly preConditions: readonly PreConditionRow[];
  readonly steps: readonly StepRow[];
  readonly criteria: readonly CriteriaRow[];
}

export interface RunSnapshot {
  readonly location: string;
  readonly caseGroups: readonly CaseGroupValue[];
  readonly rows: readonly TestRow[];
  readonly summary: SummaryValue;
  readonly error: ErrorValue | null;
}

export interface RunChanged {
  readonly location: string;
  readonly caseGroups: readonly CaseGroupValue[];
  readonly rows: readonly TestRow[];
  readonly summary: SummaryValue;
}

export interface RunFailed {
  readonly location: string;
  readonly error: ErrorValue;
}

export interface FileGone {
  readonly location: string;
}

export type ColumnName = (typeof COLUMN_NAMES)[number];
export type Folding = (typeof FOLDINGS)[number];
export type SettingsKind = (typeof SETTINGS_KINDS)[number];

export interface ColumnValue {
  readonly column: ColumnName;
  readonly folding: Folding;
}

export interface ColumnsValue {
  readonly columns: readonly ColumnValue[];
  readonly place: SettingsKind;
}
