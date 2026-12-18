import type { GroupRowScreen } from "../viewModel/case_groups.ts";
import type { Column } from "../viewModel/columns_view_model.ts";
import { SYMBOLS } from "../viewModel/look.ts";
import type { Line } from "../viewModel/row_lines.ts";
import type { ColumnScreen, RowScreen, TableScreen } from "../viewModel/table_view_model.ts";
import { escapeHtml as esc, remember, replaceHtml } from "./html.ts";

const WEIGHTS: Readonly<Record<Column, number>> = {
  SUMMARY: 16,
  SUITES: 12,
  PRE_CONDITIONS: 17,
  STEPS: 21,
  CRITERIA: 21,
};

const ID_PERCENT = 15;

function lineHtml(line: Line): string {
  const pad = line.depth > 0 ? ` style="padding-left:${line.depth * 1.2}em"` : "";
  const target = line.target === null ? "" : ` <span class="tid">(${esc(line.target)})</span>`;
  const value = line.value === null ? "" : `<span class="val">${esc(line.value)}</span>`;
  const symbol = `<span class="sym">${SYMBOLS[line.color]}</span>`;
  if (line.isHeader) {
    const note = line.note === null ? "" : `<span class="uses">${esc(line.note)}</span>`;
    return `<span class="sc s-${line.color}">${symbol}<span class="t">${esc(line.text)}</span>${note}</span>`;
  }
  const text = `${symbol}<span class="t">${esc(line.text)}</span>${target}${value}`;
  return `<span class="ln s-${line.color}"${pad}>${text}</span>`;
}

export function linesHtml(lines: readonly Line[]): string {
  return lines.length === 0 ? `<span class="none">-</span>` : lines.map(lineHtml).join("");
}

type Suites = RowScreen["suites"];

function chipsHtml(suites: Suites): string {
  if (suites.length === 0) {
    return `<span class="none">-</span>`;
  }
  const chips = suites.map((suite) => {
    const on = suite.isOn ? " on" : "";
    const name = esc(suite.name);
    return `<button class="chip${on}" data-action="suiteOpen" title="${name}">${name}</button>`;
  });
  return `<span class="chips">${chips.join("")}</span>`;
}

function idHtml(row: RowScreen): string {
  const post = row.postText === null ? "" : `<span class="post">${esc(row.postText)}</span>`;
  const symbol = `<span class="sym">${SYMBOLS[row.color]}</span>`;
  const id = `<span class="tid">${esc(row.id).replaceAll("_", "_<wbr>")}</span>`;
  return `<span class="ln s-${row.color}">${symbol}${id}${post}</span>`;
}

const CELLS: Readonly<Record<Column, (row: RowScreen) => string>> = {
  SUMMARY: (row) => esc(row.summary),
  SUITES: (row) => chipsHtml(row.suites),
  PRE_CONDITIONS: (row) => linesHtml(row.preConditions),
  STEPS: (row) => linesHtml(row.steps),
  CRITERIA: (row) => linesHtml(row.criteria),
};

export function cellHtml(row: RowScreen, column: ColumnScreen): string {
  if (column.isCollapsed) {
    return `<td class="folded"></td>`;
  }
  return `<td data-label="${esc(column.label)}">${CELLS[column.column](row)}</td>`;
}

export function tallyHtml(group: GroupRowScreen): string {
  const buttons = group.tallies.map((tally) => {
    const value = esc(`${tally.status}:${group.groupId}`);
    const text = `${SYMBOLS[tally.color]} ${esc(tally.label)} ${tally.count}`;
    return `<button class="stat s-${tally.color}" data-group-status="${value}">${text}</button>`;
  });
  return `<div class="tally">${buttons.join("")}</div>`;
}

const GROUP_CELLS: Readonly<Record<Column, (group: GroupRowScreen) => string>> = {
  SUMMARY: (group) => esc(group.summary),
  SUITES: (group) => chipsHtml(group.suites),
  PRE_CONDITIONS: (group) => linesHtml(group.preConditions),
  STEPS: (group) => linesHtml(group.steps),
  CRITERIA: (group) => linesHtml(group.criteria) + tallyHtml(group),
};

// CR-017 (UI-713): one row for the shown cases of a case group.
function groupHtml(group: GroupRowScreen, columns: readonly ColumnScreen[]): string {
  const cells = columns.map((column) =>
    column.isCollapsed
      ? `<td class="folded"></td>`
      : `<td data-label="${esc(column.label)}">${GROUP_CELLS[column.column](group)}</td>`,
  );
  const id = esc(group.groupId);
  const symbol = `<span class="sym">${SYMBOLS[group.color]}</span>`;
  const name = `<span class="ln s-${group.color}">${symbol}<span class="tid">${id}</span></span>`;
  const open = esc(group.openText);
  const go = `<button class="go-btn" title="${open}" aria-label="${open}" tabindex="-1">›</button>`;
  const axes = `<span class="axes-line">${esc(group.axesText)}</span>`;
  const head = `<td class="idcell">${go}${name}${axes}</td>`;
  return `<tr class="group" data-row="${group.index}" data-group="${id}" tabindex="0">${head}${cells.join("")}</tr>`;
}

function rowHtml(row: RowScreen | GroupRowScreen, columns: readonly ColumnScreen[]): string {
  if (row.kind === "GROUP") {
    return groupHtml(row, columns);
  }
  const cells = columns.map((column) => cellHtml(row, column)).join("");
  return `<tr data-row="${row.index}"><td class="idcell">${idHtml(row)}</td>${cells}</tr>`;
}

export function renderRows(tbody: HTMLElement, table: TableScreen): void {
  const htmls = table.rows.map((row) => rowHtml(row, table.columns));
  const existing = [...tbody.children];
  if (existing.length !== htmls.length) {
    tbody.innerHTML = htmls.join("");
    [...tbody.children].forEach((element, at) => remember(element, htmls[at] ?? ""));
    return;
  }
  existing.forEach((element, at) => replaceHtml(element, htmls[at] ?? ""));
}

function labelHtml(column: ColumnScreen): string {
  if (column.column === "SUITES") {
    const label = `${esc(column.label)} ▾`;
    return `<button class="th-label th-menu" data-action="suiteOpen">${label}</button>`;
  }
  return `<span class="th-label">${esc(column.label)}</span>`;
}

function headerHtml(column: ColumnScreen, at: number, moveText: string): string {
  const fold = esc(column.foldText);
  const name = `data-column="${column.column}"`;
  if (column.isCollapsed) {
    const button = `<button class="th-fold" data-fold="${column.column}" title="${fold}"
      aria-label="${fold}">›</button>`;
    return `<th class="folded" ${name}>${button}</th>`;
  }
  const move = esc(moveText);
  const grip = `<button class="th-grip" data-column-handle="${at}" title="${move}"
    aria-label="${move}">⠿</button>`;
  const button = `<button class="th-fold" data-fold="${column.column}" title="${fold}"
    aria-label="${fold}">‹</button>`;
  return `<th ${name}><span class="th-in">${grip}${labelHtml(column)}${button}</span></th>`;
}

export function headHtml(table: TableScreen): string {
  const headers = table.columns.map((column, at) => headerHtml(column, at, table.moveText));
  return `<th class="th-id">${esc(table.idHeader)}</th>${headers.join("")}`;
}

export function columnCols(columns: readonly ColumnScreen[], percent: number): string {
  const open = columns.filter((column) => !column.isCollapsed);
  const total = open.reduce((sum, column) => sum + WEIGHTS[column.column], 0);
  const width = (column: ColumnScreen) =>
    column.isCollapsed ? "36px" : `${(percent * WEIGHTS[column.column]) / Math.max(total, 1)}%`;
  return columns.map((column) => `<col style="width:${width(column)}">`).join("");
}

export function colsHtml(table: TableScreen): string {
  return `<col style="width:${ID_PERCENT}%">${columnCols(table.columns, 100 - ID_PERCENT)}`;
}
