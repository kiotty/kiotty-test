import { invoke } from "@tauri-apps/api/core";
import { listen, type UnlistenFn } from "@tauri-apps/api/event";
import {
  type Parsed,
  parseAddValue,
  parseColumnsValue,
  parseErrorValue,
  parseFileGone,
  parseRunChanged,
  parseRunFailed,
  parseRunSnapshot,
  parseTree,
} from "./ipc_parse.ts";
import type {
  AddValue,
  ColumnValue,
  ErrorValue,
  FileGone,
  RunChanged,
  RunFailed,
  RunSnapshot,
  Tree,
} from "./ipc_values.ts";

export type Outcome<Value> =
  | { readonly ok: true; readonly value: Value }
  | { readonly ok: false; readonly error: ErrorValue };

const BROKEN_ANSWER: ErrorValue = { code: "IO_FAILED" };

async function call<Value>(
  command: string,
  parse: (value: unknown) => Parsed<Value>,
  argumentsValue: Record<string, unknown> = {},
): Promise<Outcome<Value>> {
  try {
    const parsed = parse(await invoke(command, argumentsValue));
    return parsed.ok ? { ok: true, value: parsed.value } : { ok: false, error: BROKEN_ANSWER };
  } catch (thrown) {
    const parsed = parseErrorValue(thrown);
    return { ok: false, error: parsed.ok ? parsed.value : BROKEN_ANSWER };
  }
}

function parseNothing(value: unknown): Parsed<null> {
  return value === null || value === undefined ? { ok: true, value: null } : { ok: false };
}

export const loadTree = () => call("load_tree", parseTree);
export const loadColumns = () => call("load_columns", parseColumnsValue);
export const setColumns = (columns: readonly ColumnValue[]) =>
  call("set_columns", parseNothing, { columns });
export const addDirectory = (): Promise<Outcome<AddValue>> => call("add_directory", parseAddValue);
export const removeDirectory = (index: number) => call("remove_directory", parseTree, { index });
export const moveDirectory = (from: number, to: number) =>
  call("move_directory", parseTree, { from, to });
export const setExpanded = (index: number, expansion: "EXPANDED" | "COLLAPSED") =>
  call("set_expanded", parseTree, { index, expanded: expansion === "EXPANDED" });
export const activateFile = (location: string): Promise<Outcome<RunSnapshot>> =>
  call("activate_file", parseRunSnapshot, { location });
export const deactivateFile = () => call("deactivate_file", parseNothing);
export const deleteFile = (location: string) => call("delete_file", parseNothing, { location });

export interface ViewerListeners {
  readonly treeChanged: (tree: Tree) => void;
  readonly runChanged: (changed: RunChanged) => void;
  readonly runFailed: (failed: RunFailed) => void;
  readonly fileGone: (gone: FileGone) => void;
}

async function listenParsed<Value>(
  name: string,
  parse: (value: unknown) => Parsed<Value>,
  handle: (value: Value) => void,
): Promise<UnlistenFn> {
  return listen(name, (event) => {
    const parsed = parse(event.payload);
    if (parsed.ok) {
      handle(parsed.value);
    }
  });
}

export async function listenViewer(listeners: ViewerListeners): Promise<UnlistenFn> {
  const stops = await Promise.all([
    listenParsed("tree_changed", parseTree, listeners.treeChanged),
    listenParsed("run_changed", parseRunChanged, listeners.runChanged),
    listenParsed("run_failed", parseRunFailed, listeners.runFailed),
    listenParsed("file_gone", parseFileGone, listeners.fileGone),
  ]);
  return () => stops.forEach((stop) => stop());
}
