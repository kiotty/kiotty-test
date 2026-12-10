import { moveColumn } from "../viewModel/column_actions.ts";
import { type Direction, keyMove } from "../viewModel/reorder_drag.ts";
import type { Viewer } from "../viewModel/viewer.ts";

const KEY_DIRECTIONS: Readonly<Record<string, Direction>> = { ArrowLeft: "UP", ArrowRight: "DOWN" };

function headers(head: Element): Element[] {
  return [...head.querySelectorAll("th[data-column]")];
}

function slotAt(head: Element, x: number): number {
  const cells = headers(head);
  const slot = cells.findIndex((cell) => {
    const box = cell.getBoundingClientRect();
    return x < box.left + box.width / 2;
  });
  return slot < 0 ? cells.length : slot;
}

function showSlot(head: Element, slot: number | null): void {
  const cells = headers(head);
  cells.forEach((cell) => cell.classList.remove("drop-before", "drop-after", "drag"));
  if (slot === null) {
    return;
  }
  const before = cells[slot];
  if (before !== undefined) {
    before.classList.add("drop-before");
  } else {
    cells.at(-1)?.classList.add("drop-after");
  }
}

function gripOf(event: Event): HTMLElement | null {
  return (event.target as Element | null)?.closest<HTMLElement>("[data-column-handle]") ?? null;
}

function bindPointer(viewer: Viewer, head: HTMLElement): void {
  head.addEventListener("pointerdown", (event) => {
    const grip = gripOf(event);
    if (grip !== null && event.button <= 0) {
      event.preventDefault();
      grip.setPointerCapture(event.pointerId);
      viewer.columnDrag.start(Number(grip.dataset.columnHandle), event.pointerId);
      grip.closest("th")?.classList.add("drag");
    }
  });
  head.addEventListener("pointermove", (event) => {
    if (viewer.columnDrag.preview?.pointer === event.pointerId) {
      const slot = slotAt(head, event.clientX);
      viewer.columnDrag.over(event.pointerId, slot);
      showSlot(head, slot);
    }
  });
}

function bindRelease(viewer: Viewer, head: HTMLElement): void {
  head.addEventListener("pointerup", (event) => {
    if (viewer.columnDrag.preview?.pointer === event.pointerId) {
      showSlot(head, null);
      void moveColumn(viewer, viewer.columnDrag.finish(event.pointerId));
    }
  });
  head.addEventListener("pointercancel", (event) => {
    showSlot(head, null);
    viewer.columnDrag.cancel(event.pointerId);
  });
}

function bindKeys(viewer: Viewer, head: HTMLElement): void {
  head.addEventListener("keydown", (event) => {
    const grip = gripOf(event);
    const direction = KEY_DIRECTIONS[event.key];
    if (grip === null || direction === undefined || !event.altKey) {
      return;
    }
    event.preventDefault();
    const count = viewer.columns.columns.length;
    const move = keyMove(Number(grip.dataset.columnHandle), direction, count);
    void moveColumn(viewer, move);
    requestAnimationFrame(() => {
      head.querySelector<HTMLElement>(`[data-column-handle="${move?.to ?? -1}"]`)?.focus();
    });
  });
}

export function bindColumns(viewer: Viewer, head: HTMLElement): void {
  bindPointer(viewer, head);
  bindRelease(viewer, head);
  bindKeys(viewer, head);
}
