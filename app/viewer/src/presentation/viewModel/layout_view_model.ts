export type Layout = "WIDE" | "MEDIUM" | "NARROW";
export type Pointer = "FINE" | "COARSE";

export const WIDE_WIDTH = 900;
export const MEDIUM_WIDTH = 600;

export interface LayoutScreen {
  readonly layout: Layout;
  readonly isTouch: boolean;
  readonly isDrawerOpen: boolean;
}

export function layoutOf(width: number): Layout {
  if (width >= WIDE_WIDTH) {
    return "WIDE";
  }
  return width >= MEDIUM_WIDTH ? "MEDIUM" : "NARROW";
}

export class LayoutViewModel {
  #layout: Layout = "WIDE";
  #pointer: Pointer = "FINE";
  #isDrawerOpen = false;

  get screen(): LayoutScreen {
    return {
      layout: this.#layout,
      isTouch: this.#pointer === "COARSE",
      isDrawerOpen: this.#isDrawerOpen && this.#layout !== "WIDE",
    };
  }

  resize(width: number): void {
    this.#layout = layoutOf(width);
  }

  point(pointer: Pointer): void {
    this.#pointer = pointer;
  }

  toggleDrawer(): void {
    this.#isDrawerOpen = !this.#isDrawerOpen;
  }

  closeDrawer(): void {
    this.#isDrawerOpen = false;
  }
}
