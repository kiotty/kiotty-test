import type { DeleteDialog, Toast } from "../viewModel/dialog_view_model.ts";
import { escapeHtml as esc, setHtml } from "./html.ts";

const TOAST_MILLISECONDS = 3200;

function dialogHtml(dialog: DeleteDialog): string {
  const warning = dialog.warning === null ? "" : `<p class="warn">⚠ ${esc(dialog.warning)}</p>`;
  const cancel = `<button data-dialog="cancel">${esc(dialog.cancelText)}</button>`;
  const remove = `<button class="danger" data-dialog="delete">${esc(dialog.deleteText)}</button>`;
  return `<div class="dialog" role="dialog" aria-modal="true">
    <h3>${esc(dialog.title)}</h3><p>${esc(dialog.body)}</p>${warning}
    <div class="btns">${cancel}${remove}</div></div>`;
}

export function renderDialog(modal: HTMLElement, dialog: DeleteDialog | null): void {
  const wasShown = modal.classList.contains("show");
  modal.classList.toggle("show", dialog !== null);
  setHtml(modal, dialog === null ? "" : dialogHtml(dialog));
  if (dialog !== null && !wasShown) {
    modal.querySelector<HTMLElement>("[data-dialog=cancel]")?.focus();
  }
}

let shownSerial = 0;
let timer: ReturnType<typeof setTimeout> | undefined;

export function renderToast(element: HTMLElement, toast: Toast | null): void {
  if (toast === null || toast.serial === shownSerial) {
    return;
  }
  shownSerial = toast.serial;
  element.textContent = toast.text;
  element.className = toast.tone === "BAD" ? "toast show bad" : "toast show";
  clearTimeout(timer);
  timer = setTimeout(() => {
    element.className = "toast";
  }, TOAST_MILLISECONDS);
}
