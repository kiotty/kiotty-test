import type { Language } from "../../i18n/keys.ts";
import { ColumnsViewModel } from "./columns_view_model.ts";
import { DetailViewModel } from "./detail_view_model.ts";
import { DialogViewModel } from "./dialog_view_model.ts";
import { FilterViewModel, SuiteMenuViewModel } from "./filter_view_model.ts";
import type { GroupMenu } from "./group_actions.ts";
import { LayoutViewModel } from "./layout_view_model.ts";
import { TableViewModel } from "./table_view_model.ts";
import { TabsViewModel } from "./tabs_view_model.ts";
import { ReorderDrag } from "./reorder_drag.ts";
import { TreeViewModel } from "./tree_view_model.ts";
import type { ViewerPort } from "./viewer_port.ts";
import { syncDetails } from "./group_actions.ts";

export type Following = "ON" | "OFF";
export type Platform = "DESKTOP" | "ANDROID";

export interface Options {
  language: Language;
  following: Following;
  readonly platform: Platform;
}

export interface Viewer {
  readonly port: ViewerPort;
  readonly tree: TreeViewModel;
  readonly drag: ReorderDrag;
  readonly columnDrag: ReorderDrag;
  readonly columns: ColumnsViewModel;
  readonly tabs: TabsViewModel;
  readonly table: TableViewModel;
  readonly filters: FilterViewModel;
  readonly suiteMenu: SuiteMenuViewModel;
  readonly dialog: DialogViewModel;
  readonly layout: LayoutViewModel;
  readonly details: DetailViewModel;
  readonly options: Options;
  groupMenu: GroupMenu | null;
  // Scroll position of the original table to give back after leaving a detail screen.
  pendingScroll: number | null;
  changed: () => void;
  activation: Promise<void>;
}

async function activateOnBackend(viewer: Viewer, location: string | null): Promise<void> {
  if (location === null) {
    await viewer.port.deactivateFile();
    return;
  }
  const outcome = await viewer.port.activateFile(location);
  if (outcome.ok) {
    viewer.table.applySnapshot(outcome.value);
    syncDetails(viewer, location);
  } else if (outcome.error.code === "FILE_NOT_FOUND") {
    viewer.table.applyGone(location);
  } else {
    viewer.table.applyFailed({ location, error: outcome.error });
  }
  viewer.changed();
}

export function createViewer(
  port: ViewerPort,
  language: Language,
  platform: Platform = "DESKTOP",
): Viewer {
  const notify = (location: string | null) => {
    viewer.activation = viewer.activation.then(() => activateOnBackend(viewer, location));
  };
  const viewer: Viewer = {
    port,
    tree: new TreeViewModel(),
    drag: new ReorderDrag(),
    columnDrag: new ReorderDrag(),
    columns: new ColumnsViewModel(),
    tabs: new TabsViewModel(notify),
    table: new TableViewModel(),
    filters: new FilterViewModel(),
    suiteMenu: new SuiteMenuViewModel(),
    dialog: new DialogViewModel(),
    layout: new LayoutViewModel(),
    details: new DetailViewModel(),
    groupMenu: null,
    pendingScroll: null,
    options: { language, following: "ON", platform },
    changed: () => {},
    activation: Promise.resolve(),
  };
  return viewer;
}
