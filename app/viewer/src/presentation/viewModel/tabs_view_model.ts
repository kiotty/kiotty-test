export interface TabSource {
  readonly location: string;
  readonly name: string;
  readonly directoryLocation: string;
  readonly directoryName: string;
}

export interface TabLabel {
  readonly location: string;
  readonly text: string;
  readonly title: string;
  readonly isActive: boolean;
}

export type ActiveListener = (location: string | null) => void;

export class TabsViewModel {
  #tabs: TabSource[] = [];
  #active: string | null = null;
  readonly #notify: ActiveListener;

  constructor(notify: ActiveListener) {
    this.#notify = notify;
  }

  get active(): TabSource | null {
    return this.#tabs.find((tab) => tab.location === this.#active) ?? null;
  }

  open(source: TabSource): void {
    if (!this.#tabs.some((tab) => tab.location === source.location)) {
      this.#tabs.push(source);
    }
    this.activate(source.location);
  }

  activate(location: string | null): void {
    if (location === this.#active) {
      return;
    }
    this.#active = location;
    this.#notify(location);
  }

  close(location: string): readonly TabSource[] {
    return this.closeWhere((tab) => tab.location === location);
  }

  closeWhere(test: (tab: TabSource) => boolean): readonly TabSource[] {
    const closed = this.#tabs.filter(test);
    this.#tabs = this.#tabs.filter((tab) => !test(tab));
    if (this.active === null) {
      this.activate(this.#tabs.at(-1)?.location ?? null);
    }
    return closed;
  }

  labels(): readonly TabLabel[] {
    return this.#tabs.map((tab) => ({
      location: tab.location,
      text: this.#hasTwin(tab) ? `${tab.name} · ${tab.directoryName}` : tab.name,
      title: tab.location,
      isActive: tab.location === this.#active,
    }));
  }

  #hasTwin(tab: TabSource): boolean {
    return this.#tabs.some((other) => other !== tab && other.name === tab.name);
  }
}
