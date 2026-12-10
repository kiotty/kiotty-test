import { compileWildcard } from "../../core/wildcard.ts";
import type { TestRow, TestStatus } from "../../infra/ipc_values.ts";

export type StatusChoice = TestStatus | "ALL";

export interface Filter {
  readonly query: string;
  readonly suites: ReadonlySet<string>;
  readonly status: StatusChoice;
}

const EMPTY: Filter = { query: "", suites: new Set(), status: "ALL" };

export function suitesOf(rows: readonly TestRow[]): readonly string[] {
  return [...new Set(rows.flatMap((row) => row.suites))].sort();
}

export function applyFilter(rows: readonly TestRow[], filter: Filter): readonly TestRow[] {
  const matches = filter.query === "" ? () => true : compileWildcard(filter.query);
  const inSuites = (row: TestRow) =>
    filter.suites.size === 0 || row.suites.some((suite) => filter.suites.has(suite));
  const inStatus = (row: TestRow) => filter.status === "ALL" || row.status === filter.status;
  return rows.filter(
    (row) => (matches(row.id) || matches(row.summary)) && inSuites(row) && inStatus(row),
  );
}

export class FilterViewModel {
  readonly #filters = new Map<string, Filter>();

  filterOf(location: string): Filter {
    return this.#filters.get(location) ?? EMPTY;
  }

  setQuery(location: string, query: string): void {
    this.#filters.set(location, { ...this.filterOf(location), query });
  }

  toggleSuite(location: string, suite: string): void {
    const suites = new Set(this.filterOf(location).suites);
    if (!suites.delete(suite)) {
      suites.add(suite);
    }
    this.#filters.set(location, { ...this.filterOf(location), suites });
  }

  clearSuites(location: string): void {
    this.#filters.set(location, { ...this.filterOf(location), suites: new Set() });
  }

  setStatus(location: string, status: StatusChoice): void {
    this.#filters.set(location, { ...this.filterOf(location), status });
  }

  forget(location: string): void {
    this.#filters.delete(location);
  }
}

export function containsText(text: string, search: string): boolean {
  return text.toLowerCase().includes(search.toLowerCase());
}

export interface SuiteMenu {
  readonly isOpen: boolean;
  readonly search: string;
}

export class SuiteMenuViewModel {
  #menu: SuiteMenu = { isOpen: false, search: "" };

  get menu(): SuiteMenu {
    return this.#menu;
  }

  open(): void {
    this.#menu = { isOpen: true, search: this.#menu.search };
  }

  toggle(): void {
    this.#menu = { isOpen: !this.#menu.isOpen, search: this.#menu.search };
  }

  close(): void {
    this.#menu = { isOpen: false, search: "" };
  }

  search(text: string): void {
    this.#menu = { ...this.#menu, search: text };
  }
}
