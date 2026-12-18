import type { TabScreen } from "../viewModel/app_view_model.ts";
import type { TabMark } from "../viewModel/table_view_model.ts";
import { escapeHtml as esc, setHtml } from "./html.ts";

const MARKS: Readonly<Record<TabMark, string>> = {
  NONE: "",
  LIVE: `<span class="live">●</span>`,
  ERROR: `<span class="err">!</span>`,
  GONE: "",
};

function tabHtml(tab: TabScreen): string {
  const key = esc(tab.key);
  const active = tab.isActive ? " active" : "";
  const gone = tab.mark === "GONE" ? " gone" : "";
  const kind = tab.kindText === null ? "" : `<span class="kind">${esc(tab.kindText)}</span>`;
  return `<div class="tab${active}${gone}" data-tab="${key}" title="${esc(tab.title)}">
    ${kind}<span class="tname">${esc(tab.text)}</span>${MARKS[tab.mark]}
    <button class="x" data-close="${key}" aria-label="close">×</button></div>`;
}

export function renderTabs(bar: Element, tabs: readonly TabScreen[]): void {
  if (!setHtml(bar, tabs.map(tabHtml).join(""))) {
    return;
  }
  bar.querySelector(".tab.active")?.scrollIntoView({ block: "nearest", inline: "nearest" });
}
