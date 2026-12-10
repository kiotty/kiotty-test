import type { Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";

export interface DeleteRequest {
  readonly location: string;
  readonly name: string;
  readonly isRunning: boolean;
}

export interface DeleteDialog {
  readonly title: string;
  readonly body: string;
  readonly warning: string | null;
  readonly cancelText: string;
  readonly deleteText: string;
}

export type Tone = "NORMAL" | "BAD";

export interface Toast {
  readonly text: string;
  readonly tone: Tone;
  readonly serial: number;
}

export class DialogViewModel {
  #request: DeleteRequest | null = null;
  #toast: Toast | null = null;

  get toast(): Toast | null {
    return this.#toast;
  }

  ask(request: DeleteRequest): void {
    this.#request = request;
  }

  take(): DeleteRequest | null {
    const request = this.#request;
    this.#request = null;
    return request;
  }

  notify(text: string, tone: Tone): void {
    this.#toast = { text, tone, serial: (this.#toast?.serial ?? 0) + 1 };
  }

  build(language: Language): DeleteDialog | null {
    const request = this.#request;
    if (request === null) {
      return null;
    }
    return {
      title: lookupText("DELETE_TITLE", language, [request.name]),
      body: lookupText("DELETE_BODY", language),
      warning: request.isRunning ? lookupText("DELETE_RUNNING", language) : null,
      cancelText: lookupText("CANCEL", language),
      deleteText: lookupText("DELETE", language),
    };
  }
}
