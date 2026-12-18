import type { Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import { buildDetail, type DetailScreen } from "./detail_view_model.ts";
import type { DeleteDialog, Toast } from "./dialog_view_model.ts";
import type { MenuItem } from "./group_actions.ts";
import type { LayoutScreen } from "./layout_view_model.ts";
import { buildTable, type TableScreen, type TabMark } from "./table_view_model.ts";
import { keyOf } from "./tabs_view_model.ts";
import type { DirectoryNode } from "./tree_view_model.ts";
import type { Viewer } from "./viewer.ts";

export interface TreeScreen {
  readonly nodes: readonly DirectoryNode[];
  readonly emptyText: string | null;
  readonly addText: string;
  readonly reorderText: string;
  readonly removeText: string;
  readonly deleteText: string;
  readonly dragFrom: number | null;
}

export interface TabScreen {
  readonly key: string;
  readonly kindText: string | null;
  readonly location: string;
  readonly text: string;
  readonly title: string;
  readonly isActive: boolean;
  readonly mark: TabMark;
}

export interface FilterScreen {
  readonly placeholder: string;
  readonly query: string;
  readonly clearText: string;
  readonly followText: string;
  readonly isFollowing: boolean;
}

export interface AppScreen {
  readonly language: Language;
  readonly title: string;
  readonly languageButton: string;
  readonly menuText: string;
  readonly currentName: string;
  readonly activeLocation: string | null;
  readonly tree: TreeScreen;
  readonly tabs: readonly TabScreen[];
  readonly table: TableScreen | null;
  readonly detail: DetailScreen | null;
  readonly groupMenu: GroupMenuScreen | null;
  readonly filter: FilterScreen;
  readonly noTabText: string;
  readonly dialog: DeleteDialog | null;
  readonly toast: Toast | null;
  readonly layout: LayoutScreen;
}

export interface GroupMenuScreen {
  readonly x: number;
  readonly y: number;
  readonly items: readonly { readonly item: MenuItem; readonly label: string }[];
}

function groupMenuScreen(viewer: Viewer): GroupMenuScreen | null {
  const menu = viewer.groupMenu;
  if (menu === null) {
    return null;
  }
  const language = viewer.options.language;
  const items = [
    { item: "OPEN" as const, label: lookupText("MENU_OPEN", language) },
    { item: "NEW_TAB" as const, label: lookupText("MENU_NEW_TAB", language) },
    { item: "FAILED_TAB" as const, label: lookupText("MENU_FAILED_TAB", language) },
  ];
  return { x: menu.x, y: menu.y, items };
}

function detailScreen(viewer: Viewer): DetailScreen | null {
  const tab = viewer.tabs.active;
  const state = tab === null ? null : viewer.details.stateOf(keyOf(tab));
  const run = tab === null ? null : viewer.table.runOf(tab.location);
  if (tab === null || state === null || run === null) {
    return null;
  }
  const input = { state, run, fileName: tab.name, columns: viewer.columns.columns };
  return buildDetail(input, viewer.options.language);
}

function treeScreen(viewer: Viewer, active: string | null): TreeScreen {
  const language = viewer.options.language;
  const nodes = viewer.tree.build(language, active);
  return {
    nodes,
    emptyText: nodes.length === 0 ? lookupText("NO_DIRECTORY", language) : null,
    addText: `+ ${lookupText("OPEN_DIRECTORY", language)}`,
    reorderText: lookupText("REORDER", language),
    removeText: lookupText("REMOVE_DIRECTORY", language),
    deleteText: lookupText("DELETE", language),
    dragFrom: viewer.drag.preview?.from ?? null,
  };
}

function tabScreens(viewer: Viewer): readonly TabScreen[] {
  const groupText = lookupText("GROUP_TAB", viewer.options.language);
  return viewer.tabs.labels().map((label) => ({
    ...label,
    kindText: label.isGroup ? groupText : null,
    mark: viewer.table.markOf(label.location),
  }));
}

function filterScreen(viewer: Viewer, active: string | null): FilterScreen {
  const language = viewer.options.language;
  return {
    placeholder: lookupText("SEARCH_PLACEHOLDER", language),
    query: active === null ? "" : viewer.filters.filterOf(active).query,
    clearText: lookupText("CLEAR_SUITES", language),
    followText: lookupText("FOLLOW", language),
    isFollowing: viewer.options.following === "ON",
  };
}

function tableScreen(viewer: Viewer, active: string | null): TableScreen | null {
  const run = active === null ? null : viewer.table.runOf(active);
  if (active === null || run === null) {
    return null;
  }
  const filter = viewer.filters.filterOf(active);
  const input = { run, filter, menu: viewer.suiteMenu.menu, columns: viewer.columns.columns };
  return buildTable(input, viewer.options.language);
}

export function buildAppScreen(viewer: Viewer): AppScreen {
  const language = viewer.options.language;
  const active = viewer.tabs.active;
  const location = active?.location ?? null;
  return {
    language,
    title: lookupText("APP_TITLE", language),
    languageButton: lookupText("LANGUAGE_BUTTON", language),
    menuText: lookupText("MENU", language),
    currentName: active?.name ?? "",
    activeLocation: location,
    tree: treeScreen(viewer, location),
    tabs: tabScreens(viewer),
    table: tableScreen(viewer, location),
    detail: detailScreen(viewer),
    groupMenu: groupMenuScreen(viewer),
    filter: filterScreen(viewer, location),
    noTabText: lookupText("NO_TAB", language),
    dialog: viewer.dialog.build(language),
    toast: viewer.dialog.toast,
    layout: viewer.layout.screen,
  };
}
