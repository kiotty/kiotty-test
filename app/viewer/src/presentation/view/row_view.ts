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
  const text = `${symbol}${esc(line.text)}${target}${value}`;
  return `<span class="ln s-${line.color}"${pad}>${text}</span>`;
}

function linesHtml(lines: readonly Line[]): string {
  return lines.length === 0 ? `<span class="none">-</span>` : lines.map(lineHtml).join("");
}

function chipsHtml(row: RowScreen): string {
  if (row.suites.length === 0) {
    return `<span class="none">-</span>`;
  }
  const chips = row.suites.map((suite) => {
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
  SUITES: chipsHtml,
  PRE_CONDITIONS: (row) => linesHtml(row.preConditions),
  STEPS: (row) => linesHtml(row.steps),
  CRITERIA: (row) => linesHtml(row.criteria),
};

function cellHtml(row: RowScreen, column: ColumnScreen): string {
  if (column.isCollapsed) {
    return `<td class="folded"></td>`;
  }
  return `<td data-label="${esc(column.label)}">${CELLS[column.column](row)}</td>`;
}

function rowHtml(row: RowScreen, columns: readonly ColumnScreen[]): string {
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

export function colsHtml(table: TableScreen): string {
  const open = table.columns.filter((column) => !column.isCollapsed);
  const total = open.reduce((sum, column) => sum + WEIGHTS[column.column], 0);
  const width = (column: ColumnScreen) =>
    column.isCollapsed
      ? "36px"
      : `${((100 - ID_PERCENT) * WEIGHTS[column.column]) / Math.max(total, 1)}%`;
  const cols = table.columns.map((column) => `<col style="width:${width(column)}">`);
  return `<col style="width:${ID_PERCENT}%">${cols.join("")}`;
}
