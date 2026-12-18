import type { GridCell, GridScreen } from "../viewModel/grid_view_model.ts";
import { SYMBOLS } from "../viewModel/look.ts";
import { escapeHtml as esc } from "./html.ts";

// CR-017 (UI-715): the grid of a case group with two or more axes.

interface Option {
  readonly value: number;
  readonly label: string;
  readonly isOn: boolean;
}

export function optionsHtml(options: readonly Option[]): string {
  return options
    .map((option) => `<option value="${option.value}"${option.isOn ? " selected" : ""}>${esc(option.label)}</option>`)
    .join("");
}

function axisSelect(name: string, choices: GridScreen["rowChoices"]): string {
  const options = choices.map((choice) => ({ value: choice.axis, label: choice.label, isOn: choice.isOn }));
  return `<select data-${name}>${optionsHtml(options)}</select>`;
}

function cellHtml(cell: GridCell): string {
  switch (cell.kind) {
    case "EXCLUDED":
      return `<td class="excluded">${esc(cell.text)}</td>`;
    case "EMPTY":
      return `<td class="s-gray">·</td>`;
    case "CASES": {
      const mix = cell.mix === null ? "" : `<span class="mix">${esc(cell.mix)}</span>`;
      const at = `${cell.row},${cell.column}`;
      const flash = cell.isFlashed ? ` data-flash="1"` : "";
      return `<td${flash}><button class="s-${cell.color}" data-cell="${at}" title="${esc(cell.title)}">${SYMBOLS[cell.color]}${mix}</button></td>`;
    }
  }
}

export function gridHtml(grid: GridScreen): string {
  const fixed = grid.fixed.map(
    (axis) =>
      `<label class="fixed">${esc(axis.name)} <select data-grid-fixed="${axis.axis}">${optionsHtml(axis.options)}</select></label>`,
  );
  const controls = `<div class="grid-ctl"><label>${esc(grid.rowText)} ${axisSelect("grid-row", grid.rowChoices)}</label>
    <label>${esc(grid.columnText)} ${axisSelect("grid-column", grid.columnChoices)}</label>${fixed.join("")}</div>`;
  const head = grid.columnValues.map((value) => `<th>${esc(value)}</th>`).join("");
  const rows = grid.rows.map(
    (row) => `<tr><th class="rowh">${esc(row.value)}</th>${row.cells.map(cellHtml).join("")}</tr>`,
  );
  const table = `<div class="grid-wrap"><table class="grid"><thead><tr><th class="corner">${esc(grid.corner)}</th>${head}</tr></thead>
    <tbody>${rows.join("")}</tbody></table></div>`;
  return `${controls}${table}<div class="legend">${esc(grid.legend)}</div>`;
}
