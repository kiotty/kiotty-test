export interface Move {
  readonly from: number;
  readonly to: number;
}

export type Direction = "UP" | "DOWN";

export function slotMove(from: number, slot: number): Move | null {
  const to = slot > from ? slot - 1 : slot;
  return to === from ? null : { from, to };
}

export function keyMove(from: number, direction: Direction, count: number): Move | null {
  const to = direction === "UP" ? from - 1 : from + 1;
  return to < 0 || to >= count ? null : { from, to };
}

interface Dragging {
  readonly from: number;
  readonly pointer: number;
  slot: number | null;
}

export class ReorderDrag {
  #dragging: Dragging | null = null;

  get preview(): Readonly<Dragging> | null {
    return this.#dragging;
  }

  start(from: number, pointer: number): void {
    this.#dragging = { from, pointer, slot: null };
  }

  over(pointer: number, slot: number): void {
    if (this.#dragging?.pointer === pointer) {
      this.#dragging.slot = slot;
    }
  }

  finish(pointer: number): Move | null {
    const dragging = this.#dragging;
    if (dragging?.pointer !== pointer) {
      return null;
    }
    this.#dragging = null;
    return dragging.slot === null ? null : slotMove(dragging.from, dragging.slot);
  }

  cancel(pointer: number): void {
    if (this.#dragging?.pointer === pointer) {
      this.#dragging = null;
    }
  }
}
