import type { Outcome } from "../../infra/tauri_bridge.ts";
import type {
  AddValue,
  ColumnsValue,
  ColumnValue,
  RunSnapshot,
  Tree,
} from "../../infra/ipc_values.ts";

export type Expansion = "EXPANDED" | "COLLAPSED";

export interface ViewerPort {
  loadTree(): Promise<Outcome<Tree>>;
  loadColumns(): Promise<Outcome<ColumnsValue>>;
  setColumns(columns: readonly ColumnValue[]): Promise<Outcome<null>>;
  addDirectory(): Promise<Outcome<AddValue>>;
  removeDirectory(index: number): Promise<Outcome<Tree>>;
  moveDirectory(from: number, to: number): Promise<Outcome<Tree>>;
  setExpanded(index: number, expansion: Expansion): Promise<Outcome<Tree>>;
  activateFile(location: string): Promise<Outcome<RunSnapshot>>;
  deactivateFile(): Promise<Outcome<null>>;
  deleteFile(location: string): Promise<Outcome<null>>;
}
