import type { StatusChoice } from "../viewModel/filter_view_model.ts";
import * as groups from "../viewModel/group_actions.ts";
import type { Viewer } from "../viewModel/viewer.ts";
import type { DetailParts } from "./detail_view.ts";

// CR-017 (DSN-69, UI-713/714): mouse, touch and keys on case group rows and the detail screen.

export type Gesture = "OPEN" | "NEW_TAB" | "MENU" | "BACK" | null;

export interface PointerLike {
  readonly type: string;
  readonly button: number;
  readonly ctrlKey: boolean;
  readonly metaKey: boolean;
}

export interface KeyLike {
  readonly key: string;
  readonly ctrlKey: boolean;
  readonly metaKey: boolean;
  readonly altKey: boolean;
}

/** Left click opens in the same tab; wheel click and Ctrl+click open a group tab; button 3 goes back. */
export function pointerGesture(event: PointerLike): Gesture {
  if (event.type === "contextmenu") {
    return "MENU";
  }
  if (event.button === 3 && (event.type === "mouseup" || event.type === "auxclick")) {
    return "BACK";
  }
  if (event.type === "auxclick") {
    return event.button === 1 ? "NEW_TAB" : null;
  }
  if (event.type === "click" && event.button === 0) {
    return event.ctrlKey || event.metaKey ? "NEW_TAB" : "OPEN";
  }
  return null;
}

export function keyGesture(event: KeyLike, isOnGroup: boolean): Gesture {
  if (event.altKey && event.key === "ArrowLeft") {
    return "BACK";
  }
  if (isOnGroup && event.key === "Enter") {
    return event.ctrlKey || event.metaKey ? "NEW_TAB" : "OPEN";
  }
  return null;
}

export const LONG_PRESS_MILLISECONDS = 500;
const MOVE_LIMIT = 10;

export type Schedule = (run: () => void, milliseconds: number) => () => void;

/** A press held for 500 ms opens the menu (Android); moving the finger cancels it. */
export class LongPress {
  readonly #schedule: Schedule;
  #cancel: (() => void) | null = null;
  #x = 0;
  #y = 0;
  #fired = false;

  constructor(schedule: Schedule) {
    this.#schedule = schedule;
  }

  start(x: number, y: number, fire: () => void): void {
    this.cancel();
    this.#x = x;
    this.#y = y;
    this.#fired = false;
    this.#cancel = this.#schedule(() => {
      this.#cancel = null;
      this.#fired = true;
      fire();
    }, LONG_PRESS_MILLISECONDS);
  }

  move(x: number, y: number): void {
    if (Math.hypot(x - this.#x, y - this.#y) > MOVE_LIMIT) {
      this.cancel();
    }
  }

  cancel(): void {
    this.#cancel?.();
    this.#cancel = null;
  }

  /** True once after a press that opened the menu, so that its click does not also open the group. */
  takeFired(): boolean {
    const fired = this.#fired;
    this.#fired = false;
    return fired;
  }
}

export interface GroupTarget {
  readonly groupId: string;
  readonly status: StatusChoice;
  readonly x: number;
  readonly y: number;
  readonly scroll: number;
}

interface HistoryLike {
  readonly state: unknown;
  pushState(state: unknown, unused: string): void;
  back(): void;
}

const DETAIL_STATE = { kiottyDetail: true };

function isDetailEntry(history: HistoryLike): boolean {
  const state = history.state as { kiottyDetail?: unknown } | null;
  return state?.kiottyDetail === true;
}

/** Leaving through history keeps the Android back button and popstate in step with the screen. */
export function requestBack(viewer: Viewer, history: HistoryLike): void {
  if (groups.isInDetail(viewer) && isDetailEntry(history)) {
    history.back();
  } else {
    groups.goBack(viewer);
  }
}

export function runGesture(viewer: Viewer, gesture: Gesture, target: GroupTarget, history: HistoryLike): void {
  switch (gesture) {
    case "OPEN":
      if (groups.openGroup(viewer, target.groupId, target.status, target.scroll)) {
        history.pushState(DETAIL_STATE, "");
      }
      return;
    case "NEW_TAB":
      groups.openGroupTab(viewer, target.groupId, target.status);
      return;
    case "MENU":
      groups.showGroupMenu(viewer, { groupId: target.groupId, x: target.x, y: target.y });
      return;
    case "BACK":
      requestBack(viewer, history);
      return;
    case null:
      return;
  }
}

function statusOf(value: string): StatusChoice {
  const statuses: readonly StatusChoice[] = ["SUCCESS", "FAIL", "RUNNING", "NOT_RUN"];
  return statuses.find((status) => status === value) ?? "ALL";
}

function groupTarget(event: MouseEvent, body: HTMLElement): GroupTarget | null {
  const element = event.target as Element | null;
  const row = element?.closest<HTMLElement>("tr.group");
  if (row === null || row === undefined || element?.closest("[data-action]")) {
    return null;
  }
  const tally = element?.closest<HTMLElement>("[data-group-status]");
  const [status = "ALL"] = (tally?.dataset.groupStatus ?? "").split(":");
  const groupId = row.dataset.group ?? "";
  return { groupId, status: statusOf(status), x: event.clientX, y: event.clientY, scroll: body.scrollTop };
}

function handleDetailClick(viewer: Viewer, element: Element): boolean {
  const menuItem = element.closest<HTMLElement>("[data-menu-item]")?.dataset.menuItem;
  if (menuItem === "OPEN" || menuItem === "NEW_TAB" || menuItem === "FAILED_TAB") {
    groups.chooseMenuItem(viewer, menuItem);
    return true;
  }
  if (element.closest("[data-back]") !== null) {
    requestBack(viewer, history);
    return true;
  }
  const status = element.closest<HTMLElement>("[data-detail-status]")?.dataset.detailStatus;
  if (status !== undefined) {
    groups.setDetailStatus(viewer, statusOf(status));
    return true;
  }
  const mode = element.closest<HTMLElement>("[data-mode]")?.dataset.mode;
  if (mode === "TABLE" || mode === "GRID") {
    groups.setMode(viewer, mode);
    return true;
  }
  const cell = element.closest<HTMLElement>("[data-cell]")?.dataset.cell;
  if (cell !== undefined) {
    const [row = 0, column = 0] = cell.split(",").map(Number);
    groups.pickCell(viewer, row, column);
    return true;
  }
  return false;
}

/** Handles a click that belongs to a case group; false lets the other click handlers have it. */
export function handleGroupClick(viewer: Viewer, event: MouseEvent, body: HTMLElement, press: LongPress): boolean {
  const element = event.target as Element | null;
  if (element === null) {
    return false;
  }
  if (element.closest(".group-menu") === null) {
    groups.closeGroupMenu(viewer);
  }
  if (handleDetailClick(viewer, element)) {
    return true;
  }
  const target = groupTarget(event, body);
  if (target === null) {
    return false;
  }
  if (!press.takeFired()) {
    runGesture(viewer, pointerGesture(event), target, history);
    if (groups.isInDetail(viewer)) {
      body.scrollTop = 0;
    }
  }
  return true;
}

function bindPointer(viewer: Viewer, body: HTMLElement, press: LongPress): void {
  body.addEventListener("auxclick", (event) => {
    const target = groupTarget(event, body);
    if (target !== null && event.button === 1) {
      event.preventDefault();
      runGesture(viewer, pointerGesture(event), target, history);
    }
  });
  body.addEventListener("mousedown", (event) => {
    if (event.button === 1 && groupTarget(event, body) !== null) {
      event.preventDefault();
    }
  });
  body.addEventListener("contextmenu", (event) => {
    const target = groupTarget(event, body);
    if (target !== null) {
      event.preventDefault();
      runGesture(viewer, "MENU", target, history);
    }
  });
  body.addEventListener("pointerdown", (event) => {
    const target = groupTarget(event, body);
    if (target !== null && event.pointerType !== "mouse") {
      press.start(event.clientX, event.clientY, () => runGesture(viewer, "MENU", target, history));
    }
  });
  body.addEventListener("pointermove", (event) => press.move(event.clientX, event.clientY));
  for (const name of ["pointerup", "pointercancel", "scroll"] as const) {
    body.addEventListener(name, () => press.cancel());
  }
  document.addEventListener("mouseup", (event) => {
    if (pointerGesture(event) === "BACK" && groups.isInDetail(viewer)) {
      event.preventDefault();
      requestBack(viewer, history);
    }
  });
}

function bindKeys(viewer: Viewer, body: HTMLElement): void {
  document.addEventListener("keydown", (event) => {
    if (event.key === "Escape") {
      groups.closeGroupMenu(viewer);
    }
    const row = (event.target as Element | null)?.closest<HTMLElement>("tr.group");
    const isOnGroup = row !== null && row !== undefined && row === event.target;
    const gesture = keyGesture(event, isOnGroup);
    if (gesture === "BACK" && !groups.isInDetail(viewer)) {
      return;
    }
    if (gesture !== null) {
      event.preventDefault();
      const groupId = row?.dataset.group ?? "";
      runGesture(viewer, gesture, { groupId, status: "ALL", x: 0, y: 0, scroll: body.scrollTop }, history);
    }
  });
  addEventListener("popstate", () => {
    if (groups.isInDetail(viewer)) {
      groups.goBack(viewer);
    }
  });
}

function bindDetailInputs(viewer: Viewer, parts: DetailParts): void {
  parts.query.addEventListener("input", () => groups.setDetailQuery(viewer, parts.query.value));
  parts.hide.addEventListener("change", () => groups.setHideNotApplicable(viewer, parts.hide.checked));
  parts.body.addEventListener("change", (event) => {
    const select = event.target as HTMLSelectElement;
    const value = Number(select.value);
    const { axis, gridRow, gridColumn, gridFixed } = select.dataset;
    if (axis !== undefined) {
      groups.setAxisValue(viewer, Number(axis), value);
    } else if (gridRow !== undefined) {
      groups.chooseGridAxis(viewer, "ROW", value);
    } else if (gridColumn !== undefined) {
      groups.chooseGridAxis(viewer, "COLUMN", value);
    } else if (gridFixed !== undefined) {
      groups.fixGridAxis(viewer, Number(gridFixed), value);
    }
  });
}

export function bindGroups(viewer: Viewer, body: HTMLElement, detail: DetailParts, press: LongPress): void {
  bindPointer(viewer, body, press);
  bindKeys(viewer, body);
  bindDetailInputs(viewer, detail);
}

export function newLongPress(): LongPress {
  return new LongPress((run, milliseconds) => {
    const timer = setTimeout(run, milliseconds);
    return () => clearTimeout(timer);
  });
}
