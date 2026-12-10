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
  const location = esc(tab.location);
  const active = tab.isActive ? " active" : "";
  const gone = tab.mark === "GONE" ? " gone" : "";
  return `<div class="tab${active}${gone}" data-tab="${location}" title="${esc(tab.title)}">
    <span class="tname">${esc(tab.text)}</span>${MARKS[tab.mark]}
    <button class="x" data-close="${location}" aria-label="close">×</button></div>`;
}

export function renderTabs(bar: Element, tabs: readonly TabScreen[]): void {
  if (!setHtml(bar, tabs.map(tabHtml).join(""))) {
    return;
  }
  bar.querySelector(".tab.active")?.scrollIntoView({ block: "nearest", inline: "nearest" });
}
