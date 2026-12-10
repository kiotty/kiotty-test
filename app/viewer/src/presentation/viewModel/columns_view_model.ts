import type { Key } from "../../i18n/keys.ts";
import { COLUMN_NAMES, type ColumnName, type ColumnValue } from "../../infra/ipc_values.ts";
import type { Move } from "./reorder_drag.ts";

export const COLUMNS = COLUMN_NAMES;

export type Column = ColumnName;

export const COLUMN_KEYS: Readonly<Record<Column, Key>> = {
  SUMMARY: "HEADER_SUMMARY",
  SUITES: "HEADER_SUITES",
  PRE_CONDITIONS: "HEADER_PRE_CONDITIONS",
  STEPS: "HEADER_STEPS",
  CRITERIA: "HEADER_CRITERIA",
};

export interface ColumnState {
  readonly column: Column;
  readonly isCollapsed: boolean;
}

function isColumnOrder(values: readonly ColumnValue[]): boolean {
  const names = new Set(values.map((value) => value.column));
  return values.length === COLUMNS.length && COLUMNS.every((column) => names.has(column));
}

export class ColumnsViewModel {
  #order: Column[] = [...COLUMNS];
  readonly #collapsed = new Set<Column>();

  get columns(): readonly ColumnState[] {
    return this.#order.map((column) => ({ column, isCollapsed: this.#collapsed.has(column) }));
  }

  get values(): readonly ColumnValue[] {
    return this.columns.map(({ column, isCollapsed }) => ({
      column,
      folding: isCollapsed ? "FOLDED" : "SHOWN",
    }));
  }

  restore(values: readonly ColumnValue[]): void {
    if (!isColumnOrder(values)) {
      return;
    }
    this.#order = values.map((value) => value.column);
    this.#collapsed.clear();
    values.filter((value) => value.folding === "FOLDED").forEach((value) => {
      this.#collapsed.add(value.column);
    });
  }

  toggle(column: Column): void {
    if (!this.#collapsed.delete(column)) {
      this.#collapsed.add(column);
    }
  }

  move(move: Move | null): boolean {
    const moved = move === null ? undefined : this.#order[move.from];
    if (move === null || moved === undefined || move.to >= this.#order.length) {
      return false;
    }
    if (move.from === move.to) {
      return false;
    }
    this.#order.splice(move.from, 1);
    this.#order.splice(move.to, 0, moved);
    return true;
  }
}
