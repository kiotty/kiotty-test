import { lookupText } from "../../i18n/locale.ts";
import { TEST_STATUSES } from "../../infra/ipc_values.ts";
import { type Column, COLUMNS } from "./columns_view_model.ts";
import { report } from "./directory_actions.ts";
import type { StatusChoice } from "./filter_view_model.ts";
import type { Move } from "./reorder_drag.ts";
import type { Viewer } from "./viewer.ts";

const STATUS_CHOICES: readonly string[] = ["ALL", ...TEST_STATUSES];

export async function loadColumns(viewer: Viewer): Promise<void> {
  const outcome = await viewer.port.loadColumns();
  if (!outcome.ok) {
    return report(viewer, outcome.error);
  }
  viewer.columns.restore(outcome.value.columns);
  if (outcome.value.place === "APP_DATA" && viewer.options.platform === "DESKTOP") {
    viewer.dialog.notify(lookupText("SETTINGS_FALLBACK", viewer.options.language), "NORMAL");
  }
  viewer.changed();
}

async function saveColumns(viewer: Viewer): Promise<void> {
  viewer.changed();
  const outcome = await viewer.port.setColumns(viewer.columns.values);
  if (!outcome.ok) {
    report(viewer, outcome.error);
  }
}

export async function toggleColumn(viewer: Viewer, name: string): Promise<void> {
  const column = COLUMNS.find((candidate) => candidate === name);
  if (column !== undefined) {
    viewer.columns.toggle(column satisfies Column);
    await saveColumns(viewer);
  }
}

export async function moveColumn(viewer: Viewer, move: Move | null): Promise<void> {
  if (viewer.columns.move(move)) {
    await saveColumns(viewer);
  }
}

export function setStatus(viewer: Viewer, name: string): void {
  const location = viewer.tabs.active?.location;
  if (location === undefined || !STATUS_CHOICES.includes(name)) {
    return;
  }
  const current = viewer.filters.filterOf(location).status;
  const status = name as StatusChoice;
  viewer.filters.setStatus(location, status === current ? "ALL" : status);
  viewer.changed();
}
