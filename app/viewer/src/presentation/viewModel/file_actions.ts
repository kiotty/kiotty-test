import { lookupText } from "../../i18n/locale.ts";
import { errorText } from "./error_text.ts";
import { keyOf, type TabSource } from "./tabs_view_model.ts";
import type { Viewer } from "./viewer.ts";

export function forgetTabs(viewer: Viewer, test: (tab: TabSource) => boolean): void {
  for (const tab of viewer.tabs.closeWhere(test)) {
    viewer.details.forget(keyOf(tab));
    if (!viewer.tabs.hasLocation(tab.location)) {
      viewer.table.forget(tab.location);
      viewer.filters.forget(tab.location);
    }
  }
}

export function openFile(viewer: Viewer, location: string): void {
  const found = viewer.tree.findFile(location);
  if (found === null) {
    return;
  }
  const { file, directory, name } = found;
  const directoryLocation = directory.location;
  viewer.tabs.open({ location, name: file.name, directoryLocation, directoryName: name });
  viewer.layout.closeDrawer();
  viewer.changed();
}

export function selectTab(viewer: Viewer, key: string): void {
  viewer.groupMenu = null;
  viewer.tabs.activate(key);
  viewer.changed();
}

export function closeTab(viewer: Viewer, key: string): void {
  forgetTabs(viewer, (tab) => keyOf(tab) === key);
  viewer.changed();
}

export function askDelete(viewer: Viewer, location: string): void {
  const found = viewer.tree.findFile(location);
  if (found !== null) {
    const isRunning = found.file.state === "RUNNING";
    viewer.dialog.ask({ location, name: found.file.name, isRunning });
    viewer.changed();
  }
}

export function cancelDelete(viewer: Viewer): void {
  viewer.dialog.take();
  viewer.changed();
}

export async function confirmDelete(viewer: Viewer): Promise<void> {
  const request = viewer.dialog.take();
  viewer.changed();
  if (request === null) {
    return;
  }
  const language = viewer.options.language;
  const outcome = await viewer.port.deleteFile(request.location);
  if (outcome.ok) {
    forgetTabs(viewer, (tab) => tab.location === request.location);
    viewer.dialog.notify(lookupText("DELETED", language, [request.name]), "NORMAL");
  } else {
    const args = [request.name, errorText(outcome.error, language)];
    viewer.dialog.notify(lookupText("DELETE_FAILED", language, args), "BAD");
  }
  viewer.changed();
}
