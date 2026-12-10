import * as columns from "../viewModel/column_actions.ts";
import * as directories from "../viewModel/directory_actions.ts";
import * as files from "../viewModel/file_actions.ts";
import * as runs from "../viewModel/run_actions.ts";
import type { Viewer } from "../viewModel/viewer.ts";

type Handler = (viewer: Viewer, value: string) => unknown;

function answerDialog(viewer: Viewer, value: string): unknown {
  return value === "delete" ? files.confirmDelete(viewer) : files.cancelDelete(viewer);
}

const HANDLERS: ReadonlyArray<readonly [string, Handler]> = [
  ["close", files.closeTab],
  ["del", files.askDelete],
  ["open", files.openFile],
  ["tab", files.selectTab],
  ["toggle", (viewer, value) => directories.toggleDirectory(viewer, Number(value))],
  ["remove", (viewer, value) => directories.removeDirectory(viewer, Number(value))],
  ["add", (viewer) => directories.addDirectory(viewer)],
  ["tag", runs.toggleSuite],
  ["clearTags", (viewer) => runs.clearSuites(viewer)],
  ["fold", columns.toggleColumn],
  ["status", columns.setStatus],
  ["dialog", answerDialog],
  ["action", (viewer, value) => ACTIONS[value]?.(viewer)],
];

const ACTIONS: Readonly<Record<string, (viewer: Viewer) => void>> = {
  menu: (viewer) => {
    viewer.layout.toggleDrawer();
    viewer.changed();
  },
  scrim: (viewer) => {
    viewer.layout.closeDrawer();
    viewer.changed();
  },
  language: runs.toggleLanguage,
  suiteMenu: runs.toggleSuiteMenu,
  suiteOpen: runs.openSuiteMenu,
  follow: runs.toggleFollowing,
};

const SELECTOR = HANDLERS.map(([name]) => `[data-${name.replace(/[A-Z]/g, "-$&").toLowerCase()}]`);

export function handleClick(viewer: Viewer, event: MouseEvent): void {
  const target = event.target as Element | null;
  const element = target?.closest<HTMLElement>(SELECTOR.join(","));
  if (element === null || element === undefined) {
    return;
  }
  const found = HANDLERS.find(([name]) => element.dataset[name] !== undefined);
  if (found !== undefined) {
    event.stopPropagation();
    found[1](viewer, element.dataset[found[0]] ?? "");
  }
}

export function handleModalClick(viewer: Viewer, event: MouseEvent): void {
  if (event.target === event.currentTarget) {
    files.cancelDelete(viewer);
  }
}
