import { lookupText } from "../../i18n/locale.ts";
import type { ErrorValue, Tree } from "../../infra/ipc_values.ts";
import { errorText } from "./error_text.ts";
import { forgetTabs } from "./file_actions.ts";
import type { Move } from "./reorder_drag.ts";
import { lastSegment } from "./tree_view_model.ts";
import type { Viewer } from "./viewer.ts";

export function report(viewer: Viewer, error: ErrorValue): void {
  viewer.dialog.notify(errorText(error, viewer.options.language), "BAD");
  viewer.changed();
}

export function receiveTree(viewer: Viewer, tree: Tree): void {
  viewer.tree.setTree(tree);
  viewer.changed();
}

export async function loadDirectories(viewer: Viewer): Promise<void> {
  const outcome = await viewer.port.loadTree();
  return outcome.ok ? receiveTree(viewer, outcome.value) : report(viewer, outcome.error);
}

async function showDuplicate(viewer: Viewer, index: number): Promise<void> {
  viewer.tree.highlight(index);
  viewer.dialog.notify(lookupText("DUPLICATE_DIRECTORY", viewer.options.language), "NORMAL");
  viewer.changed();
  const outcome = await viewer.port.setExpanded(index, "EXPANDED");
  if (outcome.ok) {
    viewer.tree.setTree(outcome.value);
  }
}

export async function addDirectory(viewer: Viewer): Promise<void> {
  const outcome = await viewer.port.addDirectory();
  if (!outcome.ok) {
    return report(viewer, outcome.error);
  }
  const { result, index } = outcome.value;
  if (result !== "ADDED") {
    return result === "DUPLICATE" ? showDuplicate(viewer, index ?? 0) : undefined;
  }
  const tree = await viewer.port.loadTree();
  if (tree.ok) {
    viewer.tree.setTree(tree.value);
    viewer.tree.highlight(index ?? 0);
    viewer.changed();
  }
}

export async function removeDirectory(viewer: Viewer, index: number): Promise<void> {
  const directory = viewer.tree.tree.directories[index];
  if (directory === undefined) {
    return;
  }
  const outcome = await viewer.port.removeDirectory(index);
  if (!outcome.ok) {
    return report(viewer, outcome.error);
  }
  forgetTabs(viewer, (tab) => tab.directoryLocation === directory.location);
  viewer.tree.setTree(outcome.value);
  const name = lastSegment(directory.displayName);
  viewer.dialog.notify(lookupText("REMOVED_DIRECTORY", viewer.options.language, [name]), "NORMAL");
  viewer.changed();
}

export async function toggleDirectory(viewer: Viewer, index: number): Promise<void> {
  const directory = viewer.tree.tree.directories[index];
  if (directory === undefined) {
    return;
  }
  const expansion = directory.isExpanded ? "COLLAPSED" : "EXPANDED";
  const outcome = await viewer.port.setExpanded(index, expansion);
  return outcome.ok ? receiveTree(viewer, outcome.value) : report(viewer, outcome.error);
}

export async function moveDirectory(viewer: Viewer, move: Move | null): Promise<void> {
  if (move === null) {
    viewer.changed();
    return;
  }
  const outcome = await viewer.port.moveDirectory(move.from, move.to);
  return outcome.ok ? receiveTree(viewer, outcome.value) : report(viewer, outcome.error);
}
