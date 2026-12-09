import type { AppScreen } from "../viewModel/app_view_model.ts";

export function renderApp(root: HTMLElement, screen: AppScreen): void {
  root.innerHTML = `
    <header class="topbar"><span class="title"></span></header>
    <main class="main">
      <aside class="side"><p class="empty"></p><button class="add"></button></aside>
      <section class="content"></section>
    </main>`;
  root.querySelector(".title")!.textContent = screen.title;
  root.querySelector(".empty")!.textContent = screen.empty_message;
  root.querySelector(".add")!.textContent = `+ ${screen.open_label}`;
}
