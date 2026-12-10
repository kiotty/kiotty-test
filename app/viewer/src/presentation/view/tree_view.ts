import type { TreeScreen } from "../viewModel/app_view_model.ts";
import type { DirectoryNode, FileLine } from "../viewModel/tree_view_model.ts";
import { escapeHtml as esc, restartAnimation, setHtml } from "./html.ts";

function fileHtml(file: FileLine, tree: TreeScreen): string {
  const location = esc(file.location);
  const active = file.isActive ? " active" : "";
  return `<div class="file${active}" data-open="${location}" tabindex="0">
    <span class="dot s-${file.color}"></span><span class="fname">${esc(file.name)}</span>
    <button class="del" data-del="${location}" title="${esc(tree.deleteText)}"
      aria-label="${esc(tree.deleteText)}">🗑</button>
    <span class="time">${esc(file.time)}</span></div>`;
}

function childrenHtml(node: DirectoryNode, tree: TreeScreen): string {
  if (!node.isExpanded) {
    return "";
  }
  if (node.errorText !== null) {
    return `<div class="derr">⚠ ${esc(node.errorText)}</div>`;
  }
  if (node.emptyText !== null) {
    return `<div class="dempty">${esc(node.emptyText)}</div>`;
  }
  return node.files.map((file) => fileHtml(file, tree)).join("");
}

function nodeHtml(node: DirectoryNode, tree: TreeScreen): string {
  const dot = node.color === null ? "" : `<span class="dot s-${node.color}"></span>`;
  const reorder = esc(tree.reorderText);
  const remove = esc(tree.removeText);
  return `<div class="dir" data-dir="${node.index}">
    <div class="drow">
      <button class="handle" data-handle="${node.index}" title="${reorder}"
        aria-label="${reorder}">⠿</button>
      <button class="chev" data-toggle="${node.index}"
        aria-expanded="${node.isExpanded}">${node.isExpanded ? "▾" : "▸"}</button>
      <div class="dname" data-toggle="${node.index}" title="${esc(node.path)}">
        <b>${esc(node.name)}</b><small>${esc(node.path)}</small></div>
      <span class="cnt">${node.count}</span>${dot}
      <button class="rm" data-remove="${node.index}" title="${remove}"
        aria-label="${remove}">×</button>
    </div>${childrenHtml(node, tree)}</div>`;
}

export function renderTree(side: Element, tree: TreeScreen): boolean {
  if (tree.dragFrom !== null) {
    return false;
  }
  const empty = tree.emptyText === null ? "" : `<div class="empty">${esc(tree.emptyText)}</div>`;
  const nodes = tree.nodes.map((node) => nodeHtml(node, tree)).join("");
  const add = `<button class="add" data-add="1">${esc(tree.addText)}</button>`;
  const isChanged = setHtml(side, `${empty}${nodes}${add}`);
  for (const node of tree.nodes.filter((candidate) => candidate.isHighlighted)) {
    const element = side.querySelector(`[data-dir="${node.index}"]`);
    element?.scrollIntoView({ block: "nearest" });
    if (element !== null) {
      restartAnimation(element, "hl");
    }
  }
  return isChanged;
}
