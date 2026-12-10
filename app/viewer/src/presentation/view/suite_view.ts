import type { SuiteScreen, SuiteTag } from "../viewModel/table_view_model.ts";
import { byClass, escapeHtml as esc, setHtml } from "./html.ts";

export const SUITE_HTML = `
  <div class="tags">
    <span class="count suite-none"></span>
    <div class="suite-filter">
      <button class="suite-button" data-action="suiteMenu" aria-haspopup="true"></button>
    </div>
    <span class="suite-chosen"></span>
  </div>
  <div class="suite-menu" hidden>
    <input class="suite-search" spellcheck="false" autocomplete="off">
    <div class="suite-list"></div>
    <button class="clear" data-clear-tags="1"></button>
  </div>`;

let anchor: Element | null = null;

export function setMenuAnchor(element: Element): void {
  anchor = element;
}

function placeMenu(menu: HTMLElement): void {
  const frame = menu.offsetParent ?? document.body;
  const box = (anchor ?? frame).getBoundingClientRect();
  const outer = frame.getBoundingClientRect();
  const left = Math.min(box.left - outer.left, outer.width - menu.offsetWidth - 8);
  menu.style.left = `${Math.max(8, left)}px`;
  menu.style.top = `${box.bottom - outer.top + 4}px`;
}

export interface SuiteParts {
  readonly none: HTMLElement;
  readonly filter: HTMLElement;
  readonly button: HTMLElement;
  readonly menu: HTMLElement;
  readonly search: HTMLInputElement;
  readonly list: HTMLElement;
  readonly clear: HTMLElement;
  readonly chosen: HTMLElement;
}

export function findSuiteParts(root: ParentNode): SuiteParts {
  return {
    none: byClass(root, "suite-none"),
    filter: byClass(root, "suite-filter"),
    button: byClass(root, "suite-button"),
    menu: byClass(root, "suite-menu"),
    search: byClass<HTMLInputElement>(root, "suite-search"),
    list: byClass(root, "suite-list"),
    clear: byClass(root, "clear"),
    chosen: byClass(root, "suite-chosen"),
  };
}

function choiceHtml(choice: SuiteTag): string {
  const checked = choice.isOn ? " checked" : "";
  const name = esc(choice.name);
  const box = `<input type="checkbox" data-tag="${name}"${checked}>`;
  return `<label class="suite-item">${box}<span>${name}</span></label>`;
}

function chosenHtml(suite: SuiteScreen): string {
  if (suite.noSuiteText !== null) {
    return "";
  }
  return suite.chosen
    .map((name) => `<button class="tagbtn on" data-tag="${esc(name)}">${esc(name)} ×</button>`)
    .join("");
}

function renderMenu(parts: SuiteParts, suite: SuiteScreen): void {
  const wasHidden = parts.menu.hidden;
  parts.menu.hidden = !suite.isOpen;
  parts.button.setAttribute("aria-expanded", String(suite.isOpen));
  parts.search.placeholder = suite.searchPlaceholder;
  if (parts.search.value !== suite.search) {
    parts.search.value = suite.search;
  }
  const empty = suite.noMatchText === null ? "" : `<p class="count">${esc(suite.noMatchText)}</p>`;
  setHtml(parts.list, suite.choices.map(choiceHtml).join("") + empty);
  if (suite.isOpen && wasHidden) {
    placeMenu(parts.menu);
    parts.search.focus({ preventScroll: true });
  }
}

export function renderSuites(parts: SuiteParts, suite: SuiteScreen, clearText: string): void {
  parts.none.textContent = suite.noSuiteText ?? "";
  parts.none.hidden = suite.noSuiteText === null;
  parts.filter.hidden = suite.noSuiteText !== null;
  parts.button.textContent = `${suite.buttonText} ▾`;
  parts.clear.textContent = clearText;
  setHtml(parts.chosen, chosenHtml(suite));
  renderMenu(parts, suite);
}
