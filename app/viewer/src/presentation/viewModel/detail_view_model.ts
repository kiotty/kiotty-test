import { compileWildcard } from "../../core/wildcard.ts";
import type { Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type { CaseGroupValue, TestRow } from "../../infra/ipc_values.ts";
import { caseName, casesOf, talliesOf, worstColor } from "./case_groups.ts";
import type { ColumnState } from "./columns_view_model.ts";
import type { StatusChoice } from "./filter_view_model.ts";
import { buildGrid, type GridChoice, type GridScreen } from "./grid_view_model.ts";
import type { Color } from "./look.ts";
import {
  type ColumnScreen,
  columnScreens,
  type Notice,
  type Run,
  type RowScreen,
  rowScreen,
  type SummaryItem,
} from "./table_view_model.ts";

// CR-017 (DSN-69, UI-714): the detail screen of one case group, inside a file tab or in its own group tab.

export type ViewMode = "TABLE" | "GRID";

/** An axis value filter or a fixed grid axis that takes every value. */
export const EVERY = -1;

export interface DetailFilter {
  readonly query: string;
  readonly status: StatusChoice;
  readonly axisValues: readonly number[];
  readonly hideNotApplicable: boolean;
}

export interface DetailState {
  readonly groupId: string;
  readonly isStandalone: boolean;
  readonly filter: DetailFilter;
  readonly mode: ViewMode;
  readonly grid: GridChoice;
  // Scroll position of the original table, given back by back().
  readonly scroll: number;
}

export interface OpenOptions {
  readonly status: StatusChoice;
  readonly isStandalone: boolean;
  readonly scroll: number;
}

export function newDetail(group: CaseGroupValue, options: OpenOptions): DetailState {
  const every = group.axisNames.map(() => EVERY);
  return {
    groupId: group.id,
    isStandalone: options.isStandalone,
    filter: { query: "", status: options.status, axisValues: every, hideNotApplicable: true },
    mode: "TABLE",
    grid: { rowAxis: 0, columnAxis: Math.min(1, every.length - 1), fixed: every },
    scroll: options.scroll,
  };
}

/** Detail states by tab key. Nothing here goes to the viewer settings (UI-714). */
export class DetailViewModel {
  readonly #states = new Map<string, DetailState>();

  stateOf(key: string): DetailState | null {
    return this.#states.get(key) ?? null;
  }

  open(key: string, group: CaseGroupValue, options: OpenOptions): void {
    this.#states.set(key, newDetail(group, options));
  }

  update(key: string, change: (state: DetailState) => DetailState): void {
    const state = this.stateOf(key);
    if (state !== null) {
      this.#states.set(key, change(state));
    }
  }

  /** Leaves the detail screen of a file tab and gives the scroll position of the original table. */
  back(key: string): number | null {
    const state = this.stateOf(key);
    if (state === null || state.isStandalone) {
      return null;
    }
    this.#states.delete(key);
    return state.scroll;
  }

  forget(key: string): void {
    this.#states.delete(key);
  }

  keys(): readonly string[] {
    return [...this.#states.keys()];
  }
}

export function matchesCase(
  group: CaseGroupValue,
  filter: Pick<DetailFilter, "query" | "status">,
): (row: TestRow) => boolean {
  const matches = filter.query === "" ? () => true : compileWildcard(filter.query);
  return (row) =>
    (filter.status === "ALL" || row.status === filter.status) && matches(caseName(group, row));
}

export function detailCases(group: CaseGroupValue, rows: readonly TestRow[], filter: DetailFilter) {
  const matches = matchesCase(group, filter);
  const inAxes = (row: TestRow) =>
    filter.axisValues.every((value, axis) => value === EVERY || row.axisValues[axis] === value);
  return casesOf(rows, group).filter((row) => matches(row) && inAxes(row));
}

export interface AxisHeader {
  readonly axis: number;
  readonly name: string;
  readonly isSet: boolean;
  readonly options: readonly { readonly value: number; readonly label: string; readonly isOn: boolean }[];
}

export interface DetailRow extends RowScreen {
  readonly axisColor: Color;
  readonly axisValues: readonly string[];
}

export interface ModeItem {
  readonly mode: ViewMode;
  readonly label: string;
  readonly isOn: boolean;
}

export interface DetailScreen {
  readonly notice: Notice | null;
  readonly backText: string | null;
  readonly pathText: string;
  readonly groupId: string;
  readonly summary: string;
  readonly query: string;
  readonly queryPlaceholder: string;
  readonly hideText: string;
  readonly hideNotApplicable: boolean;
  readonly totalText: string;
  readonly excludedText: string | null;
  readonly statuses: readonly SummaryItem[];
  readonly modes: readonly ModeItem[];
  readonly mode: ViewMode;
  readonly axes: readonly AxisHeader[];
  readonly columns: readonly ColumnScreen[];
  readonly rows: readonly DetailRow[];
  readonly emptyText: string | null;
  readonly grid: GridScreen | null;
}

export interface DetailInput {
  readonly state: DetailState;
  readonly run: Run;
  readonly fileName: string;
  readonly columns: readonly ColumnState[];
}

function axisHeaders(group: CaseGroupValue, filter: DetailFilter, language: Language): AxisHeader[] {
  const all = lookupText("AXIS_ALL", language);
  return group.axisNames.map((name, axis) => {
    const chosen = filter.axisValues[axis] ?? EVERY;
    const values = (group.axisValues[axis] ?? []).map((label, value) => ({
      value,
      label,
      isOn: value === chosen,
    }));
    return { axis, name, isSet: chosen !== EVERY, options: [{ value: EVERY, label: all, isOn: chosen === EVERY }, ...values] };
  });
}

function statusItems(cases: readonly TestRow[], status: StatusChoice, language: Language): SummaryItem[] {
  return talliesOf(cases, language).map((tally) => ({
    label: tally.label,
    value: String(tally.count),
    color: tally.color,
    status: tally.status,
    isOn: tally.status === status,
  }));
}

function modeItems(group: CaseGroupValue, mode: ViewMode, language: Language): ModeItem[] {
  if (group.axisNames.length < 2) {
    return [];
  }
  return [
    { mode: "TABLE", label: lookupText("VIEW_TABLE", language), isOn: mode === "TABLE" },
    { mode: "GRID", label: lookupText("VIEW_GRID", language), isOn: mode === "GRID" },
  ];
}

function detailRow(group: CaseGroupValue, row: TestRow, input: DetailInput, language: Language): DetailRow {
  const options = { suites: new Set<string>(), hideNotApplicable: input.state.filter.hideNotApplicable };
  return {
    ...rowScreen(row, input.run, options, language),
    axisColor: worstColor([row]),
    axisValues: row.axisValues.map((value, axis) => group.axisValues[axis]?.[value] ?? ""),
  };
}

function goneScreen(input: DetailInput, language: Language): DetailScreen {
  const reason = lookupText("GROUP_GONE", language);
  return {
    notice: { title: input.state.groupId, reason },
    backText: null,
    pathText: input.fileName,
    groupId: input.state.groupId,
    summary: "",
    query: "",
    queryPlaceholder: "",
    hideText: "",
    hideNotApplicable: true,
    totalText: "",
    excludedText: null,
    statuses: [],
    modes: [],
    mode: "TABLE",
    axes: [],
    columns: [],
    rows: [],
    emptyText: null,
    grid: null,
  };
}

export function buildDetail(input: DetailInput, language: Language): DetailScreen {
  const { state, run } = input;
  const group = run.caseGroups.find((candidate) => candidate.id === state.groupId);
  if (group === undefined) {
    return goneScreen(input, language);
  }
  const all = casesOf(run.rows, group);
  const rows = detailCases(group, run.rows, state.filter);
  const isGrid = state.mode === "GRID" && group.axisNames.length >= 2;
  const example = [group.axisValues[0]?.[0] ?? "", ...group.axisNames.slice(1).map(() => "*")].join(",");
  const excluded = String(group.excludedCount);
  return {
    notice: null,
    backText: state.isStandalone ? null : lookupText("BACK", language),
    pathText: input.fileName,
    groupId: group.id,
    summary: group.summary,
    query: state.filter.query,
    queryPlaceholder: lookupText("CASE_SEARCH", language, [example]),
    hideText: lookupText("HIDE_NOT_APPLICABLE", language),
    hideNotApplicable: state.filter.hideNotApplicable,
    totalText: `${lookupText("SUMMARY_TOTAL", language)} ${all.length}`,
    excludedText: group.excludedCount > 0 ? lookupText("EXCLUDED_COUNT", language, [excluded]) : null,
    statuses: statusItems(all, state.filter.status, language),
    modes: modeItems(group, state.mode, language),
    mode: isGrid ? "GRID" : "TABLE",
    axes: axisHeaders(group, state.filter, language),
    columns: columnScreens(input.columns, language),
    rows: isGrid ? [] : rows.map((row) => detailRow(group, row, input, language)),
    emptyText: !isGrid && rows.length === 0 ? lookupText("NO_CASE", language) : null,
    grid: isGrid ? buildGrid({ group, rows: all, filter: state.filter, choice: state.grid, flashed: run.flashed }, language) : null,
  };
}
