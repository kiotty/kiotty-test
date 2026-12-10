import { formatTime } from "../../core/format.ts";
import type { Language } from "../../i18n/keys.ts";
import { lookupText } from "../../i18n/locale.ts";
import type { DirectoryValue, FileState, FileValue, Tree } from "../../infra/ipc_values.ts";
import { errorText } from "./error_text.ts";
import type { Color } from "./look.ts";

const FILE_COLORS: Readonly<Record<FileState, Color>> = {
  RUNNING: "black",
  HAS_FAILURE: "red",
  ALL_PASSED: "blue",
  UNKNOWN: "gray",
};

export interface FileLine {
  readonly location: string;
  readonly name: string;
  readonly time: string;
  readonly color: Color;
  readonly isActive: boolean;
}

export interface DirectoryNode {
  readonly index: number;
  readonly name: string;
  readonly path: string;
  readonly count: string;
  readonly color: Color | null;
  readonly isExpanded: boolean;
  readonly isHighlighted: boolean;
  readonly errorText: string | null;
  readonly emptyText: string | null;
  readonly files: readonly FileLine[];
}

export interface FoundFile {
  readonly file: FileValue;
  readonly directory: DirectoryValue;
  readonly name: string;
}

export function directoryColor(files: readonly FileValue[]): Color {
  const states = new Set(files.map((file) => file.state));
  if (states.has("HAS_FAILURE")) {
    return "red";
  }
  if (states.has("RUNNING")) {
    return "black";
  }
  return states.size === 1 && states.has("ALL_PASSED") ? "blue" : "gray";
}

export function lastSegment(path: string): string {
  const pieces = path.split(/[\\/]/).filter((piece) => piece.length > 0);
  return pieces.at(-1) ?? path;
}

function fileLine(file: FileValue, active: string | null): FileLine {
  return {
    location: file.location,
    name: file.name,
    time: formatTime(file.modifiedMilliseconds),
    color: FILE_COLORS[file.state],
    isActive: file.location === active,
  };
}

function nodeOf(directory: DirectoryValue, index: number, language: Language): DirectoryNode {
  const error = directory.error === null ? null : errorText(directory.error, language);
  const isEmpty = error === null && directory.files.length === 0;
  return {
    index,
    name: lastSegment(directory.displayName),
    path: directory.displayName,
    count: error === null ? String(directory.files.length) : "",
    color: error === null ? directoryColor(directory.files) : null,
    isExpanded: directory.isExpanded,
    isHighlighted: false,
    errorText: error,
    emptyText: isEmpty ? lookupText("NO_FILES", language) : null,
    files: [],
  };
}

export class TreeViewModel {
  #tree: Tree = { directories: [] };
  #highlight: number | null = null;

  get tree(): Tree {
    return this.#tree;
  }

  setTree(tree: Tree): void {
    this.#tree = tree;
  }

  highlight(index: number): void {
    const directories = this.#tree.directories.map((directory, at) =>
      at === index ? { ...directory, isExpanded: true } : directory,
    );
    this.#tree = { directories };
    this.#highlight = index;
  }

  build(language: Language, active: string | null): readonly DirectoryNode[] {
    const highlight = this.#highlight;
    this.#highlight = null;
    return this.#tree.directories.map((directory, index) => ({
      ...nodeOf(directory, index, language),
      isHighlighted: index === highlight,
      files: directory.files.map((file) => fileLine(file, active)),
    }));
  }

  findFile(location: string): FoundFile | null {
    for (const directory of this.#tree.directories) {
      const file = directory.files.find((candidate) => candidate.location === location);
      if (file !== undefined) {
        return { file, directory, name: lastSegment(directory.displayName) };
      }
    }
    return null;
  }
}
