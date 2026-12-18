export interface TabSource {
  readonly location: string;
  readonly name: string;
  readonly directoryLocation: string;
  readonly directoryName: string;
  // CR-017 (DSN-69): a GROUP tab shows the detail screen of one case group of the file.
  readonly groupId?: string;
}

export interface TabLabel {
  readonly key: string;
  readonly location: string;
  readonly text: string;
  readonly title: string;
  readonly isActive: boolean;
  readonly isGroup: boolean;
}

export type ActiveListener = (location: string | null) => void;

/** A file tab is told apart by its path; a group tab by the path and the group ID. */
export function tabKey(location: string, groupId?: string): string {
  return groupId === undefined ? location : JSON.stringify([location, groupId]);
}

export function keyOf(tab: TabSource): string {
  return tabKey(tab.location, tab.groupId);
}

export class TabsViewModel {
  #tabs: TabSource[] = [];
  #active: string | null = null;
  readonly #notify: ActiveListener;

  constructor(notify: ActiveListener) {
    this.#notify = notify;
  }

  get active(): TabSource | null {
    return this.#tabs.find((tab) => keyOf(tab) === this.#active) ?? null;
  }

  open(source: TabSource): void {
    const key = keyOf(source);
    if (!this.#tabs.some((tab) => keyOf(tab) === key)) {
      this.#tabs.push(source);
    }
    this.activate(key);
  }

  /** Every activation tells the backend the file, also when a group tab of the same file becomes active. */
  activate(key: string | null): void {
    if (key === this.#active) {
      return;
    }
    this.#active = key;
    this.#notify(this.active?.location ?? null);
  }

  close(key: string): readonly TabSource[] {
    return this.closeWhere((tab) => keyOf(tab) === key);
  }

  closeWhere(test: (tab: TabSource) => boolean): readonly TabSource[] {
    const closed = this.#tabs.filter(test);
    this.#tabs = this.#tabs.filter((tab) => !test(tab));
    if (this.active === null) {
      const last = this.#tabs.at(-1);
      this.activate(last === undefined ? null : keyOf(last));
    }
    return closed;
  }

  labels(): readonly TabLabel[] {
    return this.#tabs.map((tab) => {
      const key = keyOf(tab);
      const name = this.#hasTwin(tab) ? `${tab.name} · ${tab.directoryName}` : tab.name;
      return {
        key,
        location: tab.location,
        text: tab.groupId === undefined ? name : `${tab.groupId} · ${name}`,
        title: tab.location,
        isActive: key === this.#active,
        isGroup: tab.groupId !== undefined,
      };
    });
  }

  hasLocation(location: string): boolean {
    return this.#tabs.some((tab) => tab.location === location);
  }

  #hasTwin(tab: TabSource): boolean {
    return this.#tabs.some(
      (other) => other.groupId === undefined && other.location !== tab.location && other.name === tab.name,
    );
  }
}
