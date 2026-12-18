import { type AppScreen, buildAppScreen } from "../viewModel/app_view_model.ts";
import { cancelDelete, openFile } from "../viewModel/file_actions.ts";
import { closeSuiteMenu, searchSuites, setQuery } from "../viewModel/run_actions.ts";
import type { Viewer } from "../viewModel/viewer.ts";
import { handleClick, handleModalClick } from "./click_binding.ts";
import { renderGroupMenu } from "./context_menu_view.ts";
import { DETAIL_HTML, type DetailParts, findDetailParts, renderDetail } from "./detail_view.ts";
import { renderDialog, renderToast } from "./dialog_view.ts";
import { bindDrag, bindKeys, restoreFocus } from "./drag_binding.ts";
import { bindGroups, handleGroupClick, newLongPress } from "./group_binding.ts";
import { byClass } from "./html.ts";
import { findTableParts, renderTable, TABLE_HTML, type TableParts } from "./table_view.ts";
import { bindColumns } from "./column_binding.ts";
import { setMenuAnchor } from "./suite_view.ts";
import { renderTabs } from "./tabs_view.ts";
import { renderTree } from "./tree_view.ts";

const APP_HTML = `
  <header class="topbar">
    <button class="menu" data-action="menu">☰</button>
    <span class="title"></span><span class="cur"></span><span class="spacer"></span>
    <button class="lang" data-action="language"></button>
  </header>
  <div class="main">
    <aside class="side"></aside>
    <div class="scrim" data-action="scrim"></div>
    <section class="content"><nav class="tabs"></nav><div class="body">${TABLE_HTML}${DETAIL_HTML}</div></section>
  </div>
  <div class="group-menu" hidden></div>
  <div class="modal"></div>
  <div class="toast"></div>`;

interface Parts {
  readonly root: HTMLElement;
  readonly title: HTMLElement;
  readonly current: HTMLElement;
  readonly language: HTMLElement;
  readonly menu: HTMLElement;
  readonly side: HTMLElement;
  readonly tabs: HTMLElement;
  readonly table: TableParts;
  readonly body: HTMLElement;
  readonly detail: DetailParts;
  readonly groupMenu: HTMLElement;
  readonly modal: HTMLElement;
  readonly toast: HTMLElement;
}

function findParts(root: HTMLElement): Parts {
  return {
    root,
    title: byClass(root, "title"),
    current: byClass(root, "cur"),
    language: byClass(root, "lang"),
    menu: byClass(root, "menu"),
    side: byClass(root, "side"),
    tabs: byClass(root, "tabs"),
    table: findTableParts(byClass(root, "body")),
    body: byClass(root, "body"),
    detail: findDetailParts(byClass(root, "body")),
    groupMenu: byClass(root, "group-menu"),
    modal: byClass(root, "modal"),
    toast: byClass(root, "toast"),
  };
}

function render(parts: Parts, screen: AppScreen): void {
  document.documentElement.lang = screen.language;
  parts.root.classList.toggle("touch", screen.layout.isTouch);
  parts.root.classList.toggle("drawer", screen.layout.isDrawerOpen);
  parts.title.textContent = screen.title;
  parts.current.textContent = screen.currentName;
  parts.language.textContent = screen.languageButton;
  parts.menu.setAttribute("aria-label", screen.menuText);
  if (renderTree(parts.side, screen.tree)) {
    restoreFocus(parts.side);
  }
  renderTabs(parts.tabs, screen.tabs);
  renderTable(parts.table, screen);
  const generation = `${screen.table?.generation ?? 0}:${screen.activeLocation}`;
  if (renderDetail(parts.detail, screen.detail, generation)) {
    parts.table.run.hidden = true;
    parts.table.notice.hidden = true;
  } else {
    parts.table.notice.hidden = false;
  }
  renderGroupMenu(parts.groupMenu, screen.groupMenu);
  renderDialog(parts.modal, screen.dialog);
  renderToast(parts.toast, screen.toast);
}

function bindKeyboard(viewer: Viewer, parts: Parts): void {
  document.addEventListener("keydown", (event) => {
    if (event.key === "Escape" && parts.modal.classList.contains("show")) {
      cancelDelete(viewer);
    } else if (event.key === "Escape") {
      closeSuiteMenu(viewer);
    }
  });
  parts.side.addEventListener("keydown", (event) => {
    const file = (event.target as HTMLElement).closest<HTMLElement>("[data-open]");
    if (event.key === "Enter" && file !== null && file === event.target) {
      openFile(viewer, file.dataset.open ?? "");
    }
  });
}

function bindLayout(viewer: Viewer, root: HTMLElement): void {
  const coarse = matchMedia("(pointer: coarse)");
  const point = () => viewer.layout.point(coarse.matches ? "COARSE" : "FINE");
  coarse.addEventListener("change", () => {
    point();
    viewer.changed();
  });
  point();
  new ResizeObserver(() => {
    viewer.layout.resize(root.clientWidth);
    viewer.changed();
  }).observe(root);
}

const MENU_OPENERS = "[data-action=suiteOpen], [data-action=suiteMenu]";

function closeOutside(viewer: Viewer, event: MouseEvent): void {
  const target = event.target as Element | null;
  const opener = target?.closest(MENU_OPENERS) ?? null;
  if (opener !== null) {
    setMenuAnchor(opener);
  } else if (target?.closest(".suite-menu") === null) {
    closeSuiteMenu(viewer);
  }
}

export function mountApp(root: HTMLElement, viewer: Viewer): void {
  root.innerHTML = APP_HTML;
  const parts = findParts(root);
  let isQueued = false;
  viewer.changed = () => {
    if (!isQueued) {
      isQueued = true;
      requestAnimationFrame(() => {
        isQueued = false;
        render(parts, buildAppScreen(viewer));
        if (viewer.pendingScroll !== null) {
          parts.body.scrollTop = viewer.pendingScroll;
          viewer.pendingScroll = null;
        }
      });
    }
  };
  const press = newLongPress();
  root.addEventListener("click", (event) => {
    closeOutside(viewer, event);
    if (!handleGroupClick(viewer, event, parts.body, press)) {
      handleClick(viewer, event);
    }
  });
  const search = parts.table.suites.search;
  search.addEventListener("input", () => searchSuites(viewer, search.value));
  parts.modal.addEventListener("click", (event) => handleModalClick(viewer, event));
  parts.table.query.addEventListener("input", () => setQuery(viewer, parts.table.query.value));
  bindColumns(viewer, parts.table.head);
  bindDrag(viewer, parts.side);
  bindKeys(viewer, parts.side);
  bindKeyboard(viewer, parts);
  bindLayout(viewer, root);
  bindGroups(viewer, parts.body, parts.detail, press);
  viewer.changed();
}
