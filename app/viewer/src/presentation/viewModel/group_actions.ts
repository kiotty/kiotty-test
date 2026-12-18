import { findGroup } from "./case_groups.ts";
import { EVERY, type DetailFilter, type DetailState, type ViewMode } from "./detail_view_model.ts";
import type { StatusChoice } from "./filter_view_model.ts";
import { cellFilter, chooseAxis, fixAxis } from "./grid_view_model.ts";
import { keyOf } from "./tabs_view_model.ts";
import type { Viewer } from "./viewer.ts";

// CR-017 (DSN-69): user actions on case group rows, the detail screen, the grid and the group menu.

export type MenuItem = "OPEN" | "NEW_TAB" | "FAILED_TAB";

export interface GroupMenu {
  readonly groupId: string;
  readonly x: number;
  readonly y: number;
}

function activeKey(viewer: Viewer): string | null {
  const tab = viewer.tabs.active;
  return tab === null ? null : keyOf(tab);
}

function groupOf(viewer: Viewer, groupId: string) {
  const location = viewer.tabs.active?.location;
  const run = location === undefined ? null : viewer.table.runOf(location);
  return run === null ? null : findGroup(run.caseGroups, groupId);
}

/** Opens the detail screen in the same tab; the original table keeps its filter and scroll position. */
export function openGroup(viewer: Viewer, groupId: string, status: StatusChoice, scroll = 0): boolean {
  const key = activeKey(viewer);
  const group = groupOf(viewer, groupId);
  if (key === null || group === null || viewer.details.stateOf(key) !== null) {
    return false;
  }
  viewer.details.open(key, group, { status, isStandalone: false, scroll });
  viewer.groupMenu = null;
  viewer.changed();
  return true;
}

/** Opens the detail screen as a group tab, or brings the tab that is already open to the front. */
export function openGroupTab(viewer: Viewer, groupId: string, status: StatusChoice): void {
  const source = viewer.tabs.active;
  const group = groupOf(viewer, groupId);
  if (source === null || group === null) {
    return;
  }
  const tab = { ...source, groupId };
  if (viewer.details.stateOf(keyOf(tab)) === null) {
    viewer.details.open(keyOf(tab), group, { status, isStandalone: true, scroll: 0 });
  }
  viewer.groupMenu = null;
  viewer.tabs.open(tab);
  viewer.changed();
}

export function goBack(viewer: Viewer): boolean {
  const key = activeKey(viewer);
  const scroll = key === null ? null : viewer.details.back(key);
  if (scroll === null) {
    return false;
  }
  viewer.pendingScroll = scroll;
  viewer.changed();
  return true;
}

export function isInDetail(viewer: Viewer): boolean {
  const key = activeKey(viewer);
  const state = key === null ? null : viewer.details.stateOf(key);
  return state !== null && !state.isStandalone;
}

function updateDetail(viewer: Viewer, change: (state: DetailState) => DetailState): void {
  const key = activeKey(viewer);
  if (key !== null) {
    viewer.details.update(key, change);
    viewer.changed();
  }
}

function updateFilter(viewer: Viewer, change: (filter: DetailFilter) => Partial<DetailFilter>): void {
  updateDetail(viewer, (state) => ({ ...state, filter: { ...state.filter, ...change(state.filter) } }));
}

export function setDetailQuery(viewer: Viewer, query: string): void {
  updateFilter(viewer, () => ({ query }));
}

/** Pressing the status that is on turns the status filter off. */
export function setDetailStatus(viewer: Viewer, status: StatusChoice): void {
  updateFilter(viewer, (filter) => ({ status: filter.status === status ? "ALL" : status }));
}

export function setAxisValue(viewer: Viewer, axis: number, value: number): void {
  updateFilter(viewer, (filter) => ({
    axisValues: filter.axisValues.map((old, at) => (at === axis ? value : old)),
  }));
}

export function setHideNotApplicable(viewer: Viewer, hideNotApplicable: boolean): void {
  updateFilter(viewer, () => ({ hideNotApplicable }));
}

export function setMode(viewer: Viewer, mode: ViewMode): void {
  updateDetail(viewer, (state) => ({ ...state, mode }));
}

export function chooseGridAxis(viewer: Viewer, side: "ROW" | "COLUMN", axis: number): void {
  updateDetail(viewer, (state) => ({ ...state, grid: chooseAxis(state.grid, side, axis) }));
}

export function fixGridAxis(viewer: Viewer, axis: number, value: number): void {
  updateDetail(viewer, (state) => ({ ...state, grid: fixAxis(state.grid, axis, value) }));
}

/** A grid cell shows its cases in the table: the axis filter becomes the cell's values (UI-715). */
export function pickCell(viewer: Viewer, row: number, column: number): void {
  updateDetail(viewer, (state) => ({
    ...state,
    mode: "TABLE",
    filter: { ...state.filter, axisValues: cellFilter(state.grid, row, column) },
  }));
}

export function showGroupMenu(viewer: Viewer, menu: GroupMenu): void {
  viewer.groupMenu = menu;
  viewer.changed();
}

export function closeGroupMenu(viewer: Viewer): void {
  if (viewer.groupMenu !== null) {
    viewer.groupMenu = null;
    viewer.changed();
  }
}

export function chooseMenuItem(viewer: Viewer, item: MenuItem, scroll = 0): void {
  const menu = viewer.groupMenu;
  if (menu === null) {
    return;
  }
  viewer.groupMenu = null;
  if (item === "OPEN") {
    openGroup(viewer, menu.groupId, "ALL", scroll);
  } else {
    openGroupTab(viewer, menu.groupId, item === "FAILED_TAB" ? "FAIL" : "ALL");
  }
  viewer.changed();
}

/** A new run without the group sends a file tab back to its table (UI-714); a group tab shows a notice. */
export function syncDetails(viewer: Viewer, location: string): void {
  const run = viewer.table.runOf(location);
  if (run === null || run.rows.length === 0) {
    return;
  }
  const tab = viewer.tabs.active;
  if (tab === null || tab.location !== location) {
    return;
  }
  const key = keyOf(tab);
  const state = viewer.details.stateOf(key);
  if (state !== null && !state.isStandalone && findGroup(run.caseGroups, state.groupId) === null) {
    viewer.pendingScroll = viewer.details.back(key);
  }
}

export { EVERY };
