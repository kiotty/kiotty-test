const ENTITIES: Readonly<Record<string, string>> = {
  "&": "&amp;",
  "<": "&lt;",
  ">": "&gt;",
  '"': "&quot;",
  "'": "&#39;",
};

const written = new WeakMap<Element, string>();

export function escapeHtml(text: string): string {
  return text.replace(/[&<>"']/g, (letter) => ENTITIES[letter] ?? letter);
}

export function setHtml(element: Element, html: string): boolean {
  if (written.get(element) === html) {
    return false;
  }
  written.set(element, html);
  element.innerHTML = html;
  return true;
}

export function replaceHtml(element: Element, html: string): Element {
  if (written.get(element) === html) {
    return element;
  }
  const holder = document.createElement("template");
  holder.innerHTML = html;
  const created = holder.content.firstElementChild ?? element;
  element.replaceWith(created);
  written.set(created, html);
  return created;
}

export function remember(element: Element, html: string): void {
  written.set(element, html);
}

export function restartAnimation(element: Element, name: string): void {
  element.classList.remove(name);
  void (element as HTMLElement).offsetWidth;
  element.classList.add(name);
}

export function byClass<Kind extends Element = HTMLElement>(root: ParentNode, name: string): Kind {
  const found = root.querySelector<Kind>(`.${name}`);
  if (found === null) {
    throw new Error(name);
  }
  return found;
}
