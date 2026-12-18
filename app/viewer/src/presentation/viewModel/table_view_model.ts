import { formatTime } from "../../core/format.ts";
import type { Key, Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type {
  CaseGroupValue,
  ErrorValue,
  RunChanged,
  RunFailed,
  RunSnapshot,
  SummaryValue,
  TestRow,
} from "../../infra/ipc_values.ts";
import { type Column, COLUMN_KEYS, type ColumnState } from "./columns_view_model.ts";
import { errorText } from "./error_text.ts";
import {
  applyFilter,
  containsText,
  type Filter,
  type StatusChoice,
  type SuiteMenu,
  suitesOf,
} from "./filter_view_model.ts";
import type { Color } from "./look.ts";
import { arrangeRows, type GroupRowScreen, groupRowScreen } from "./case_groups.ts";
import { criteriaLines, type Line, preConditionLines, stepLines, TEST_COLORS } from "./row_lines.ts";

export interface Run {
  readonly caseGroups: readonly CaseGroupValue[];
  readonly rows: readonly TestRow[];
  readonly summary: SummaryValue | null;
  readonly error: ErrorValue | null;
  readonly isGone: boolean;
  readonly flashed: ReadonlySet<number>;
  readonly generation: number;
}

export interface RowScreen {
  readonly kind: "TEST";
  readonly index: number;
  readonly id: string;
  readonly color: Color;
  readonly postText: string | null;
  readonly summary: string;
  readonly suites: readonly SuiteTag[];
  readonly preConditions: readonly Line[];
  readonly steps: readonly Line[];
  readonly criteria: readonly Line[];
  readonly isFlashed: boolean;
}

export interface SummaryItem {
  readonly label: string;
  readonly value: string;
  readonly color: Color | null;
  readonly status: StatusChoice;
  readonly isOn: boolean;
}

export interface ColumnScreen {
  readonly column: Column;
  readonly label: string;
  readonly isCollapsed: boolean;
  readonly foldText: string;
}

export interface SuiteTag {
  readonly name: string;
  readonly isOn: boolean;
}

export interface SuiteScreen {
  readonly noSuiteText: string | null;
  readonly buttonText: string;
  readonly isOpen: boolean;
  readonly search: string;
  readonly searchPlaceholder: string;
  readonly choices: readonly SuiteTag[];
  readonly chosen: readonly string[];
  readonly noMatchText: string | null;
}

export interface Notice {
  readonly title: string;
  readonly reason: string;
}

export interface TableScreen {
  readonly notice: Notice | null;
  readonly banners: readonly string[];
  readonly shownText: string;
  readonly suite: SuiteScreen;
  readonly summary: readonly SummaryItem[];
  readonly startedText: string;
  readonly idHeader: string;
  readonly columns: readonly ColumnScreen[];
  readonly moveText: string;
  readonly statusText: string;
  readonly rows: readonly (RowScreen | GroupRowScreen)[];
  readonly generation: number;
  readonly runningIndex: number | null;
}

export type TabMark = "NONE" | "LIVE" | "ERROR" | "GONE";

const EMPTY_RUN: Run = {
  caseGroups: [],
  rows: [],
  summary: null,
  error: null,
  isGone: false,
  flashed: new Set(),
  generation: 0,
};

function mergeRows(rows: readonly TestRow[], changed: readonly TestRow[]): readonly TestRow[] {
  const merged = [...rows];
  for (const row of changed) {
    merged[row.index] = row;
  }
  return merged;
}

interface SummaryCount {
  readonly key: Key;
  readonly status: StatusChoice;
  readonly color: Color | null;
  readonly value: (summary: SummaryValue) => number;
}

const SUMMARY_COUNTS: readonly SummaryCount[] = [
  { key: "SUMMARY_TOTAL", status: "ALL", color: null, value: (summary) => summary.total },
  { key: "SUMMARY_PASSED", status: "SUCCESS", color: "blue", value: (summary) => summary.passed },
  { key: "SUMMARY_FAILED", status: "FAIL", color: "red", value: (summary) => summary.failed },
  { key: "SUMMARY_RUNNING", status: "RUNNING", color: null, value: (summary) => summary.running },
  { key: "SUMMARY_NOT_RUN", status: "NOT_RUN", color: "gray", value: (summary) => summary.notRun },
];

function summaryItems(run: Run, filter: Filter, language: Language): readonly SummaryItem[] {
  return SUMMARY_COUNTS.map((count) => ({
    label: lookupText(count.key, language),
    value: String(run.summary === null ? 0 : count.value(run.summary)),
    color: count.color,
    status: count.status,
    isOn: count.status === filter.status,
  }));
}

export function columnScreens(columns: readonly ColumnState[], language: Language): ColumnScreen[] {
  return columns.map(({ column, isCollapsed }) => {
    const label = lookupText(COLUMN_KEYS[column], language);
    const foldKey = isCollapsed ? "UNFOLD_COLUMN" : "FOLD_COLUMN";
    return { column, label, isCollapsed, foldText: lookupText(foldKey, language, [label]) };
  });
}

function startedText(summary: SummaryValue | null, language: Language): string {
  const started = summary?.startedAtMilliseconds ?? null;
  const time = started === null ? "-" : formatTime(started);
  return `${lookupText("SUMMARY_STARTED", language)} ${time}`;
}

export interface RowOptions {
  readonly suites: ReadonlySet<string>;
  readonly hideNotApplicable: boolean;
}

export function rowScreen(row: TestRow, run: Run, options: RowOptions, language: Language): RowScreen {
  const isPost = row.kind === "POST_CONDITION";
  const hide = options.hideNotApplicable;
  return {
    kind: "TEST",
    index: row.index,
    id: row.id,
    color: TEST_COLORS[row.status],
    postText: isPost ? lookupText("POST_CONDITION_MARK", language) : null,
    summary: row.summary,
    suites: row.suites.map((name) => ({ name, isOn: options.suites.has(name) })),
    preConditions: preConditionLines(row, run.rows),
    steps: stepLines(row, hide),
    criteria: criteriaLines(row, language, hide),
    isFlashed: run.flashed.has(row.index),
  };
}

function noticeOf(run: Run, language: Language): Notice | null {
  if (run.error === null || run.rows.length > 0) {
    return null;
  }
  return { title: lookupText("ERROR_TITLE", language), reason: errorText(run.error, language) };
}

function bannersOf(run: Run, language: Language): readonly string[] {
  const banners: string[] = [];
  if (run.isGone) {
    banners.push(lookupText("GONE_BANNER", language));
  }
  if (run.error !== null && run.rows.length > 0) {
    banners.push(errorText(run.error, language));
  }
  return banners;
}

function suiteButton(filter: Filter, language: Language): string {
  const count = filter.suites.size;
  const chosen = count === 0 ? "SUITE_ALL" : "SUITE_SELECTED";
  const label = lookupText("SUITE_BUTTON", language);
  return `${label}: ${lookupText(chosen, language, [String(count)])}`;
}

function suiteScreen(run: Run, filter: Filter, menu: SuiteMenu, language: Language): SuiteScreen {
  const names = suitesOf(run.rows);
  const found = names.filter((name) => containsText(name, menu.search));
  return {
    noSuiteText: names.length === 0 ? lookupText("NO_SUITE", language) : null,
    buttonText: suiteButton(filter, language),
    isOpen: menu.isOpen && names.length > 0,
    search: menu.search,
    searchPlaceholder: lookupText("SUITE_SEARCH", language),
    choices: found.map((name) => ({ name, isOn: filter.suites.has(name) })),
    chosen: [...filter.suites].sort(),
    noMatchText: found.length === 0 ? lookupText("SUITE_NO_MATCH", language) : null,
  };
}

export interface TableInput {
  readonly run: Run;
  readonly filter: Filter;
  readonly menu: SuiteMenu;
  readonly columns: readonly ColumnState[];
}

export function buildTable(input: TableInput, language: Language): TableScreen {
  const { run, filter, menu } = input;
  const shown = applyFilter(run.rows, filter);
  const counts = [String(shown.length), String(run.rows.length)];
  const running = run.rows.find((row) => row.status === "RUNNING");
  const options = { suites: filter.suites, hideNotApplicable: false };
  const rows = arrangeRows(shown, run.caseGroups).map((item) =>
    item.kind === "TEST"
      ? rowScreen(item.row, run, options, language)
      : groupRowScreen({ ...item, allRows: run.rows, filter, flashed: run.flashed }, language),
  );
  const runningGroup = rows.find(
    (row) => row.kind === "GROUP" && running !== undefined && running.caseGroup !== null &&
      run.caseGroups[running.caseGroup]?.id === row.groupId,
  );
  return {
    notice: noticeOf(run, language),
    banners: bannersOf(run, language),
    shownText: lookupText("SHOWN", language, counts),
    suite: suiteScreen(run, filter, menu, language),
    summary: summaryItems(run, filter, language),
    startedText: startedText(run.summary, language),
    idHeader: lookupText("HEADER_ID", language),
    columns: columnScreens(input.columns, language),
    moveText: lookupText("MOVE_COLUMN", language),
    statusText: lookupText("SHOW_STATUS", language),
    rows,
    generation: run.generation,
    runningIndex: runningGroup?.index ?? running?.index ?? null,
  };
}

export class TableViewModel {
  readonly #runs = new Map<string, Run>();

  runOf(location: string): Run | null {
    return this.#runs.get(location) ?? null;
  }

  applySnapshot(snapshot: RunSnapshot): void {
    const { location, caseGroups, rows, summary, error } = snapshot;
    const generation = (this.runOf(location)?.generation ?? 0) + 1;
    this.#runs.set(location, { ...EMPTY_RUN, caseGroups, rows, summary, error, generation });
  }

  applyChanged(changed: RunChanged): void {
    const run = this.runOf(changed.location);
    if (run === null) {
      return;
    }
    const isWhole = changed.rows.length === changed.summary.total;
    const merged = isWhole ? changed.rows : mergeRows(run.rows, changed.rows);
    this.#runs.set(changed.location, {
      ...run,
      caseGroups: changed.caseGroups,
      rows: merged.slice(0, changed.summary.total),
      error: isWhole ? null : run.error,
      summary: changed.summary,
      flashed: new Set(changed.rows.map((row) => row.index)),
      generation: run.generation + 1,
    });
  }

  applyFailed(failed: RunFailed): void {
    const run = this.runOf(failed.location) ?? EMPTY_RUN;
    this.#runs.set(failed.location, { ...run, error: failed.error });
  }

  applyGone(location: string): void {
    const run = this.runOf(location) ?? EMPTY_RUN;
    this.#runs.set(location, { ...run, isGone: true });
  }

  forget(location: string): void {
    this.#runs.delete(location);
  }

  markOf(location: string): TabMark {
    const run = this.runOf(location);
    if (run?.isGone) {
      return "GONE";
    }
    if (run?.error) {
      return "ERROR";
    }
    return run?.summary?.isEnded === false ? "LIVE" : "NONE";
  }
}
