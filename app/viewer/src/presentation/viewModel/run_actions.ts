import { otherLanguage } from "../../i18n/locale.ts";
import type { FileGone, RunChanged, RunFailed } from "../../infra/ipc_values.ts";
import { syncDetails } from "./group_actions.ts";
import type { Viewer } from "./viewer.ts";

export function receiveChanged(viewer: Viewer, changed: RunChanged): void {
  viewer.table.applyChanged(changed);
  syncDetails(viewer, changed.location);
  viewer.changed();
}

export function receiveFailed(viewer: Viewer, failed: RunFailed): void {
  viewer.table.applyFailed(failed);
  viewer.changed();
}

export function receiveGone(viewer: Viewer, gone: FileGone): void {
  viewer.table.applyGone(gone.location);
  viewer.changed();
}

function activeLocation(viewer: Viewer): string | null {
  return viewer.tabs.active?.location ?? null;
}

export function setQuery(viewer: Viewer, query: string): void {
  const location = activeLocation(viewer);
  if (location !== null) {
    viewer.filters.setQuery(location, query);
    viewer.changed();
  }
}

export function toggleSuite(viewer: Viewer, suite: string): void {
  const location = activeLocation(viewer);
  if (location !== null) {
    viewer.filters.toggleSuite(location, suite);
    viewer.changed();
  }
}

export function clearSuites(viewer: Viewer): void {
  const location = activeLocation(viewer);
  if (location !== null) {
    viewer.filters.clearSuites(location);
    viewer.changed();
  }
}

export function toggleFollowing(viewer: Viewer): void {
  viewer.options.following = viewer.options.following === "ON" ? "OFF" : "ON";
  viewer.changed();
}

export function toggleLanguage(viewer: Viewer): void {
  viewer.options.language = otherLanguage(viewer.options.language);
  viewer.changed();
}

export function toggleSuiteMenu(viewer: Viewer): void {
  viewer.suiteMenu.toggle();
  viewer.changed();
}

export function openSuiteMenu(viewer: Viewer): void {
  viewer.suiteMenu.open();
  viewer.changed();
}

export function closeSuiteMenu(viewer: Viewer): void {
  if (viewer.suiteMenu.menu.isOpen) {
    viewer.suiteMenu.close();
    viewer.changed();
  }
}

export function searchSuites(viewer: Viewer, text: string): void {
  viewer.suiteMenu.search(text);
  viewer.changed();
}
