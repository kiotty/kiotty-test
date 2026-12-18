import type { Outcome } from "../../src/infra/tauri_bridge.ts";
import type {
  AddValue,
  ColumnsValue,
  ColumnValue,
  ErrorValue,
  RunSnapshot,
  Tree,
} from "../../src/infra/ipc_values.ts";
import type { Expansion, ViewerPort } from "../../src/presentation/viewModel/viewer_port.ts";

const ok = <Value>(value: Value): Promise<Outcome<Value>> => Promise.resolve({ ok: true, value });

export class FakePort implements ViewerPort {
  readonly calls: string[] = [];
  tree: Tree = { directories: [] };
  added: AddValue = { result: "CANCELLED" };
  columns: ColumnsValue = { columns: [], place: "BESIDE_APP" };
  saveError: ErrorValue | null = null;
  saved: (readonly ColumnValue[])[] = [];
  readonly snapshots = new Map<string, RunSnapshot>();

  loadTree() {
    this.calls.push("loadTree");
    return ok(this.tree);
  }
  loadColumns() {
    this.calls.push("loadColumns");
    return ok(this.columns);
  }
  setColumns(columns: readonly ColumnValue[]): Promise<Outcome<null>> {
    this.saved.push(columns);
    if (this.saveError !== null) {
      return Promise.resolve({ ok: false, error: this.saveError });
    }
    return ok(null);
  }
  addDirectory() {
    this.calls.push("addDirectory");
    return ok(this.added);
  }
  removeDirectory(index: number) {
    this.calls.push(`removeDirectory(${index})`);
    return ok(this.tree);
  }
  moveDirectory(from: number, to: number) {
    this.calls.push(`moveDirectory(${from}, ${to})`);
    return ok(this.tree);
  }
  setExpanded(index: number, expansion: Expansion) {
    this.calls.push(`setExpanded(${index}, ${expansion})`);
    const isExpanded = expansion === "EXPANDED";
    const directories = this.tree.directories.map((directory, at) =>
      at === index ? { ...directory, isExpanded } : directory,
    );
    this.tree = { directories };
    return ok(this.tree);
  }
  activateFile(location: string): Promise<Outcome<RunSnapshot>> {
    this.calls.push(`activateFile(${location})`);
    const snapshot = this.snapshots.get(location);
    if (snapshot !== undefined) {
      return ok(snapshot);
    }
    return Promise.resolve({ ok: false, error: { code: "FILE_NOT_FOUND" } });
  }
  deactivateFile() {
    this.calls.push("deactivateFile");
    return ok(null);
  }
  deleteFile(location: string) {
    this.calls.push(`deleteFile(${location})`);
    return ok(null);
  }
}
