import type { GroupMenuScreen } from "../viewModel/app_view_model.ts";
import { escapeHtml as esc, setHtml } from "./html.ts";

// CR-017 (UI-713): the menu of a case group row, opened by a right click or a long press.

export function renderGroupMenu(element: HTMLElement, menu: GroupMenuScreen | null): void {
  element.hidden = menu === null;
  if (menu === null) {
    setHtml(element, "");
    return;
  }
  const items = menu.items.map(
    (item) => `<button data-menu-item="${item.item}">${esc(item.label)}</button>`,
  );
  setHtml(element, items.join(""));
  const width = element.offsetWidth;
  const height = element.offsetHeight;
  element.style.left = `${Math.max(0, Math.min(menu.x, innerWidth - width - 4))}px`;
  element.style.top = `${Math.max(0, Math.min(menu.y, innerHeight - height - 4))}px`;
}
