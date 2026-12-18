import type { DetailRow, DetailScreen } from "../viewModel/detail_view_model.ts";
import { SYMBOLS } from "../viewModel/look.ts";
import { gridHtml, optionsHtml } from "./grid_view.ts";
import { byClass, escapeHtml as esc, restartAnimation, setHtml } from "./html.ts";
import { cellHtml, columnCols } from "./row_view.ts";

// CR-017 (UI-714): the detail screen of one case group.

export const DETAIL_HTML = `
  <div class="detail" hidden>
    <div class="crumb"></div>
    <div class="detail-notice"></div>
    <div class="detail-main">
      <div class="filters"><input class="detail-query" spellcheck="false" autocomplete="off">
        <label class="toggle"><input type="checkbox" class="detail-hide" data-detail-hide="1">
          <span class="hide-text"></span></label></div>
      <div class="summary detail-summary"></div>
      <div class="detail-body"></div>
    </div>
  </div>`;

export interface DetailParts {
  readonly root: HTMLElement;
  readonly crumb: HTMLElement;
  readonly notice: HTMLElement;
  readonly main: HTMLElement;
  readonly query: HTMLInputElement;
  readonly hide: HTMLInputElement;
  readonly hideText: HTMLElement;
  readonly summary: HTMLElement;
  readonly body: HTMLElement;
}

export function findDetailParts(root: ParentNode): DetailParts {
  return {
    root: byClass(root, "detail"),
    crumb: byClass(root, "crumb"),
    notice: byClass(root, "detail-notice"),
    main: byClass(root, "detail-main"),
    query: byClass<HTMLInputElement>(root, "detail-query"),
    hide: byClass<HTMLInputElement>(root, "detail-hide"),
    hideText: byClass(root, "hide-text"),
    summary: byClass(root, "detail-summary"),
    body: byClass(root, "detail-body"),
  };
}

function crumbHtml(detail: DetailScreen): string {
  const back = detail.backText === null ? "" : `<button class="back" data-back="1">${esc(detail.backText)}</button>`;
  const title = detail.summary === "" ? "" : ` · ${esc(detail.summary)}`;
  return `${back}<span class="path">${esc(detail.pathText)} ›</span>
    <span class="title"><span class="tid">${esc(detail.groupId)}</span>${title}</span>`;
}

function summaryHtml(detail: DetailScreen): string {
  const excluded = detail.excludedText === null ? "" : ` <span class="chip">${esc(detail.excludedText)}</span>`;
  const statuses = detail.statuses.map((item) => {
    const look = `stat s-${item.color ?? "black"}${item.isOn ? " on" : ""}`;
    const text = `${SYMBOLS[item.color ?? "black"]} ${esc(item.label)} <b>${esc(item.value)}</b>`;
    return `<button class="${look}" data-detail-status="${item.status}" aria-pressed="${item.isOn}">${text}</button>`;
  });
  const modes = detail.modes.map(
    (mode) => `<button class="${mode.isOn ? "on" : ""}" data-mode="${mode.mode}">${esc(mode.label)}</button>`,
  );
  const seg = modes.length === 0 ? "" : `<span class="seg">${modes.join("")}</span>`;
  return `<span>${esc(detail.totalText)}${excluded}</span>${statuses.join("")}${seg}`;
}

function axisCellHtml(row: DetailRow, value: string, axis: number, name: string): string {
  if (axis > 0) {
    return `<td data-label="${esc(name)}"><span class="axv">${esc(value)}</span></td>`;
  }
  const symbol = `<span class="sym">${SYMBOLS[row.axisColor]}</span>`;
  return `<td class="idcell"><span class="ln s-${row.axisColor}">${symbol}<span class="tid">${esc(value)}</span></span></td>`;
}

function tableHtml(detail: DetailScreen): string {
  const axisPercent = Math.max(8, Math.floor(22 / Math.max(detail.axes.length, 1)));
  const cols =
    detail.axes.map(() => `<col style="width:${axisPercent}%">`).join("") +
    columnCols(detail.columns, 100 - axisPercent * detail.axes.length);
  const axisHeads = detail.axes.map(
    (axis) =>
      `<th class="th-axis">${esc(axis.name)}<select data-axis="${axis.axis}" class="${axis.isSet ? "set" : ""}">${optionsHtml(axis.options)}</select></th>`,
  );
  const heads = detail.columns.map((column) =>
    column.isCollapsed ? `<th class="folded"></th>` : `<th><span class="th-label">${esc(column.label)}</span></th>`,
  );
  const rows = detail.rows.map((row) => {
    const axes = row.axisValues.map((value, axis) => axisCellHtml(row, value, axis, detail.axes[axis]?.name ?? "")).join("");
    const cells = detail.columns.map((column) => cellHtml(row, column)).join("");
    const flash = row.isFlashed ? ` data-flash="1"` : "";
    return `<tr data-row="${row.index}"${flash}>${axes}${cells}</tr>`;
  });
  const span = detail.axes.length + detail.columns.length;
  const empty = detail.emptyText === null ? "" : `<tr><td colspan="${span}" class="s-gray">${esc(detail.emptyText)}</td></tr>`;
  return `<table class="detail-table"><colgroup>${cols}</colgroup><thead><tr>${axisHeads.join("")}${heads.join("")}</tr></thead>
    <tbody>${rows.join("")}${empty}</tbody></table>`;
}

let shownFlash = "";

function flashChanges(parts: DetailParts, generation: string): void {
  if (generation === shownFlash) {
    return;
  }
  shownFlash = generation;
  for (const element of parts.body.querySelectorAll("[data-flash]")) {
    restartAnimation(element, "flash");
  }
}

/** Shows the detail screen and hides the original table; returns false when there is none. */
export function renderDetail(parts: DetailParts, detail: DetailScreen | null, generation: string): boolean {
  parts.root.hidden = detail === null;
  if (detail === null) {
    return false;
  }
  setHtml(parts.crumb, crumbHtml(detail));
  const notice = detail.notice;
  const noticeHtml =
    notice === null ? "" : `<div class="notice"><div class="icon">⚠️</div><h3>${esc(notice.title)}</h3><p>${esc(notice.reason)}</p></div>`;
  setHtml(parts.notice, noticeHtml);
  parts.main.hidden = notice !== null;
  if (notice !== null) {
    return true;
  }
  parts.query.placeholder = detail.queryPlaceholder;
  if (parts.query.value !== detail.query) {
    parts.query.value = detail.query;
  }
  parts.hide.checked = detail.hideNotApplicable;
  parts.hideText.textContent = detail.hideText;
  setHtml(parts.summary, summaryHtml(detail));
  setHtml(parts.body, detail.grid === null ? tableHtml(detail) : gridHtml(detail.grid));
  flashChanges(parts, generation);
  return true;
}
