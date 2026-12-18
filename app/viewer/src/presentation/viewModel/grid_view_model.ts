import type { Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type { CaseGroupValue, TestRow } from "../../infra/ipc_values.ts";
import { compileWildcard } from "../../core/wildcard.ts";
import { caseName, worstColor } from "./case_groups.ts";
import type { StatusChoice } from "./filter_view_model.ts";
import type { Color } from "./look.ts";

// CR-017 (DSN-69, UI-715): the grid of a case group with two or more axes.

const EVERY = -1;

export interface GridChoice {
  readonly rowAxis: number;
  readonly columnAxis: number;
  // A value of every axis that is neither the row nor the column axis, or EVERY.
  readonly fixed: readonly number[];
}

export type GridCell =
  | {
      readonly kind: "CASES";
      readonly row: number;
      readonly column: number;
      readonly color: Color;
      readonly mix: string | null;
      readonly title: string;
      readonly isFlashed: boolean;
    }
  | { readonly kind: "EXCLUDED"; readonly text: string }
  | { readonly kind: "EMPTY" };

export interface AxisChoice {
  readonly axis: number;
  readonly label: string;
  readonly isOn: boolean;
}

export interface FixedAxis {
  readonly axis: number;
  readonly name: string;
  readonly options: readonly { readonly value: number; readonly label: string; readonly isOn: boolean }[];
}

export interface GridScreen {
  readonly rowText: string;
  readonly columnText: string;
  readonly rowChoices: readonly AxisChoice[];
  readonly columnChoices: readonly AxisChoice[];
  readonly fixed: readonly FixedAxis[];
  readonly corner: string;
  readonly columnValues: readonly string[];
  readonly rows: readonly { readonly value: string; readonly cells: readonly GridCell[] }[];
  readonly legend: string;
}

export interface GridInput {
  readonly group: CaseGroupValue;
  // Every case of the group; the filter below narrows them.
  readonly rows: readonly TestRow[];
  readonly filter: { readonly query: string; readonly status: StatusChoice };
  readonly choice: GridChoice;
  readonly flashed: ReadonlySet<number>;
}

/** Choosing the axis that the other side shows swaps the two (UI-715). */
export function chooseAxis(choice: GridChoice, side: "ROW" | "COLUMN", axis: number): GridChoice {
  if (side === "ROW") {
    const columnAxis = axis === choice.columnAxis ? choice.rowAxis : choice.columnAxis;
    return { ...choice, rowAxis: axis, columnAxis };
  }
  const rowAxis = axis === choice.rowAxis ? choice.columnAxis : choice.rowAxis;
  return { ...choice, rowAxis, columnAxis: axis };
}

export function fixAxis(choice: GridChoice, axis: number, value: number): GridChoice {
  return { ...choice, fixed: choice.fixed.map((old, at) => (at === axis ? value : old)) };
}

/** The axis filter that shows the cases of one cell in the table. */
export function cellFilter(choice: GridChoice, row: number, column: number): readonly number[] {
  return choice.fixed.map((value, axis) => {
    if (axis === choice.rowAxis) {
      return row;
    }
    return axis === choice.columnAxis ? column : value;
  });
}

function otherAxes(group: CaseGroupValue, choice: GridChoice): number[] {
  return group.axisNames.map((_, axis) => axis).filter((axis) => axis !== choice.rowAxis && axis !== choice.columnAxis);
}

function cellOf(input: GridInput, matched: (row: TestRow) => boolean, row: number, column: number, language: Language): GridCell {
  const { group, choice } = input;
  const others = otherAxes(group, choice);
  const inCell = (test: TestRow) =>
    test.axisValues[choice.rowAxis] === row &&
    test.axisValues[choice.columnAxis] === column &&
    others.every((axis) => (choice.fixed[axis] ?? EVERY) === EVERY || test.axisValues[axis] === choice.fixed[axis]);
  const defined = input.rows.filter(inCell);
  if (defined.length === 0) {
    return { kind: "EXCLUDED", text: lookupText("EXCLUDED", language) };
  }
  const shown = defined.filter(matched);
  if (shown.length === 0) {
    return { kind: "EMPTY" };
  }
  const passed = shown.filter((test) => test.status === "SUCCESS").length;
  const rowName = group.axisValues[choice.rowAxis]?.[row] ?? "";
  const columnName = group.axisValues[choice.columnAxis]?.[column] ?? "";
  return {
    kind: "CASES",
    row,
    column,
    color: worstColor(shown),
    mix: shown.length > 1 ? `${passed}/${shown.length}` : null,
    title: `${rowName} · ${columnName}`,
    isFlashed: shown.some((test) => input.flashed.has(test.index)),
  };
}

export function buildGrid(input: GridInput, language: Language): GridScreen {
  const { group, choice, filter } = input;
  const names = group.axisNames;
  const byName = filter.query === "" ? () => true : compileWildcard(filter.query);
  const matched = (test: TestRow) =>
    (filter.status === "ALL" || test.status === filter.status) && byName(caseName(group, test));
  const choices = (chosen: number) => names.map((label, axis) => ({ axis, label, isOn: axis === chosen }));
  const every = lookupText("GRID_EVERY", language);
  const fixed = otherAxes(group, choice).map((axis) => {
    const chosen = choice.fixed[axis] ?? EVERY;
    const values = (group.axisValues[axis] ?? []).map((label, value) => ({ value, label, isOn: value === chosen }));
    return { axis, name: names[axis] ?? "", options: [{ value: EVERY, label: every, isOn: chosen === EVERY }, ...values] };
  });
  const rowValues = group.axisValues[choice.rowAxis] ?? [];
  const columnValues = group.axisValues[choice.columnAxis] ?? [];
  return {
    rowText: lookupText("GRID_ROW", language),
    columnText: lookupText("GRID_COLUMN", language),
    rowChoices: choices(choice.rowAxis),
    columnChoices: choices(choice.columnAxis),
    fixed,
    corner: lookupText("GRID_CORNER", language, [names[choice.rowAxis] ?? "", names[choice.columnAxis] ?? ""]),
    columnValues,
    rows: rowValues.map((value, row) => ({
      value,
      cells: columnValues.map((_, column) => cellOf(input, matched, row, column, language)),
    })),
    legend: lookupText("GRID_LEGEND", language),
  };
}
