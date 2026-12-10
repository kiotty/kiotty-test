import { moveDirectory } from "../viewModel/directory_actions.ts";
import { type Direction, keyMove } from "../viewModel/reorder_drag.ts";
import type { Viewer } from "../viewModel/viewer.ts";

const KEY_DIRECTIONS: Readonly<Record<string, Direction>> = { ArrowUp: "UP", ArrowDown: "DOWN" };

function slotAt(side: Element, y: number): number {
  const rows = [...side.querySelectorAll(".dir > .drow")];
  const slot = rows.findIndex((row) => {
    const box = row.getBoundingClientRect();
    return y < box.top + box.height / 2;
  });
  return slot < 0 ? rows.length : slot;
}

function showSlot(side: Element, slot: number): void {
  const nodes = [...side.querySelectorAll(".dir")];
  nodes.forEach((node) => node.classList.remove("drop-before", "drop-after"));
  const before = nodes[slot];
  if (before !== undefined) {
    before.classList.add("drop-before");
  } else {
    nodes.at(-1)?.classList.add("drop-after");
  }
}

function clearDrag(side: Element): void {
  for (const node of side.querySelectorAll(".dir")) {
    node.classList.remove("drag", "drop-before", "drop-after");
  }
}

function handleOf(event: Event): HTMLElement | null {
  return (event.target as Element | null)?.closest<HTMLElement>("[data-handle]") ?? null;
}

export function bindDrag(viewer: Viewer, side: HTMLElement): void {
  side.addEventListener("pointerdown", (event) => {
    const handle = handleOf(event);
    if (handle === null || event.button > 0) {
      return;
    }
    event.preventDefault();
    handle.setPointerCapture(event.pointerId);
    viewer.drag.start(Number(handle.dataset.handle), event.pointerId);
    handle.closest(".dir")?.classList.add("drag");
  });
  side.addEventListener("pointermove", (event) => {
    if (viewer.drag.preview?.pointer === event.pointerId) {
      const slot = slotAt(side, event.clientY);
      viewer.drag.over(event.pointerId, slot);
      showSlot(side, slot);
    }
  });
  side.addEventListener("pointerup", (event) => {
    if (viewer.drag.preview?.pointer === event.pointerId) {
      clearDrag(side);
      void moveDirectory(viewer, viewer.drag.finish(event.pointerId));
    }
  });
  side.addEventListener("pointercancel", (event) => {
    clearDrag(side);
    viewer.drag.cancel(event.pointerId);
    viewer.changed();
  });
}

let focusAfterMove: number | null = null;

export function bindKeys(viewer: Viewer, side: HTMLElement): void {
  side.addEventListener("keydown", (event) => {
    const handle = handleOf(event);
    const direction = KEY_DIRECTIONS[event.key];
    if (handle === null || direction === undefined || !event.altKey) {
      return;
    }
    event.preventDefault();
    const count = viewer.tree.tree.directories.length;
    const move = keyMove(Number(handle.dataset.handle), direction, count);
    focusAfterMove = move?.to ?? null;
    void moveDirectory(viewer, move);
  });
}

export function restoreFocus(side: HTMLElement): void {
  if (focusAfterMove !== null) {
    side.querySelector<HTMLElement>(`[data-handle="${focusAfterMove}"]`)?.focus();
    focusAfterMove = null;
  }
}
