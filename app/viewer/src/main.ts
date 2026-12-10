import { chooseLanguage } from "./i18n/locale.ts";
import * as bridge from "./infra/tauri_bridge.ts";
import { mountApp } from "./presentation/view/app_view.ts";
import { loadDirectories, receiveTree } from "./presentation/viewModel/directory_actions.ts";
import { loadColumns } from "./presentation/viewModel/column_actions.ts";
import * as runs from "./presentation/viewModel/run_actions.ts";
import { createViewer } from "./presentation/viewModel/viewer.ts";

async function start(): Promise<void> {
  const platform = /android/i.test(navigator.userAgent) ? "ANDROID" : "DESKTOP";
  const viewer = createViewer(bridge, chooseLanguage(navigator.language), platform);
  mountApp(document.getElementById("app")!, viewer);
  await bridge.listenViewer({
    treeChanged: (tree) => receiveTree(viewer, tree),
    runChanged: (changed) => runs.receiveChanged(viewer, changed),
    runFailed: (failed) => runs.receiveFailed(viewer, failed),
    fileGone: (gone) => runs.receiveGone(viewer, gone),
  });
  await loadColumns(viewer);
  await loadDirectories(viewer);
}

void start();
