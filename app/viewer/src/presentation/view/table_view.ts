import type { AppScreen, FilterScreen } from "../viewModel/app_view_model.ts";
import type { TableScreen } from "../viewModel/table_view_model.ts";
import { colsHtml, headHtml, renderRows } from "./row_view.ts";
import { findSuiteParts, renderSuites, SUITE_HTML, type SuiteParts } from "./suite_view.ts";
import {
  byClass,
  escapeHtml as esc,
  restartAnimation,
  setHtml,
} from "./html.ts";

export interface TableParts {
  readonly notice: HTMLElement;
  readonly run: HTMLElement;
  readonly banners: HTMLElement;
  readonly query: HTMLInputElement;
  readonly count: HTMLElement;
  readonly suites: SuiteParts;
  readonly summary: HTMLElement;
  readonly follow: HTMLInputElement;
  readonly followText: HTMLElement;
  readonly cols: HTMLElement;
  readonly head: HTMLElement;
  readonly rows: HTMLElement;
}

export const TABLE_HTML = `
  <div class="notice-area"></div>
  <div class="run">
    <div class="banners"></div>
    <div class="filters"><input class="query" spellcheck="false" autocomplete="off">
      <span class="count"></span></div>
    ${SUITE_HTML}
    <div class="summary"><span class="items"></span>
      <label class="follow"><input type="checkbox" class="follow-box" data-action="follow">
        <span class="follow-text"></span></label></div>
    <table><colgroup class="cols"></colgroup><thead><tr class="head"></tr></thead>
      <tbody class="rows"></tbody></table>
  </div>`;

export function findTableParts(body: ParentNode): TableParts {
  return {
    notice: byClass(body, "notice-area"),
    run: byClass(body, "run"),
    banners: byClass(body, "banners"),
    query: byClass<HTMLInputElement>(body, "query"),
    count: byClass(body, "count"),
    suites: findSuiteParts(body),
    summary: byClass(body, "items"),
    follow: byClass<HTMLInputElement>(body, "follow-box"),
    followText: byClass(body, "follow-text"),
    cols: byClass(body, "cols"),
    head: byClass(body, "head"),
    rows: byClass(body, "rows"),
  };
}

function summaryHtml(table: TableScreen): string {
  const items = table.summary.map((item) => {
    const look = `stat${item.color === null ? "" : ` s-${item.color}`}${item.isOn ? " on" : ""}`;
    const title = ` title="${esc(table.statusText)}" aria-pressed="${item.isOn}"`;
    const text = `${esc(item.label)} <b>${esc(item.value)}</b>`;
    return `<button class="${look}" data-status="${item.status}"${title}>${text}</button>`;
  });
  return `${items.join("")}<span class="count">${esc(table.startedText)}</span>`;
}

function renderFilter(parts: TableParts, table: TableScreen, filter: FilterScreen): void {
  parts.query.placeholder = filter.placeholder;
  if (parts.query.value !== filter.query) {
    parts.query.value = filter.query;
  }
  parts.count.textContent = table.shownText;
  renderSuites(parts.suites, table.suite, filter.clearText);
  parts.follow.checked = filter.isFollowing;
  parts.followText.textContent = filter.followText;
}

function noticeHtml(screen: AppScreen): string {
  if (screen.table === null) {
    return `<div class="notice"><div class="icon">📂</div><p>${esc(screen.noTabText)}</p></div>`;
  }
  const notice = screen.table.notice;
  if (notice === null) {
    return "";
  }
  const reason = `<p>${esc(notice.reason)}</p>`;
  const title = `<h3>${esc(notice.title)}</h3>`;
  return `<div class="notice"><div class="icon">⚠️</div>${title}${reason}</div>`;
}

function renderNotice(parts: TableParts, screen: AppScreen): boolean {
  const html = noticeHtml(screen);
  setHtml(parts.notice, html);
  parts.run.hidden = html !== "";
  return html === "";
}

let shownChange = "";

function markChanges(parts: TableParts, table: TableScreen, screen: AppScreen): void {
  const change = `${table.generation}:${screen.activeLocation}`;
  if (change === shownChange) {
    return;
  }
  shownChange = change;
  for (const row of table.rows.filter((candidate) => candidate.isFlashed)) {
    const element = parts.rows.querySelector(`[data-row="${row.index}"]`);
    if (element !== null) {
      restartAnimation(element, "flash");
    }
  }
  const running = parts.rows.querySelector(`[data-row="${table.runningIndex ?? -1}"]`);
  if (screen.filter.isFollowing && running !== null) {
    running.scrollIntoView({ block: "nearest" });
  }
}

export function renderTable(parts: TableParts, screen: AppScreen): void {
  const table = screen.table;
  if (!renderNotice(parts, screen) || table === null) {
    return;
  }
  const banners = table.banners.map((text) => `<div class="banner">${esc(text)}</div>`);
  setHtml(parts.banners, banners.join(""));
  renderFilter(parts, table, screen.filter);
  setHtml(parts.summary, summaryHtml(table));
  setHtml(parts.cols, colsHtml(table));
  setHtml(parts.head, headHtml(table));
  renderRows(parts.rows, table);
  markChanges(parts, table, screen);
}
