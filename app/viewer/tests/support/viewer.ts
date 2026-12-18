import type { CaseGroupValue, TestRow } from "../../src/infra/ipc_values.ts";
import { createViewer, type Viewer } from "../../src/presentation/viewModel/viewer.ts";
import { caseGroup, caseRow, scenarioSteps, snapshotOf } from "./cases.ts";
import { FakePort } from "./fake_port.ts";

export const LOCATION = "D/run.ktf";

function sixCases(): { group: CaseGroupValue; rows: TestRow[] } {
  const group = caseGroup(0, "T2", [["X", ["A", "B"]], ["Y", ["p", "q", "r"]]]);
  const rows = [0, 1].flatMap((x) =>
    [0, 1, 2].map((y) => {
      const failed = x === 1 && y === 1;
      return caseRow(x * 3 + y, group, [x, y], { status: failed ? "FAIL" : "SUCCESS", steps: scenarioSteps(y === 2, failed) });
    }),
  );
  return { group, rows };
}

export async function openedViewer(groupsAndRows = sixCases()): Promise<{ viewer: Viewer; port: FakePort }> {
  const port = new FakePort();
  port.snapshots.set(LOCATION, snapshotOf(LOCATION, [groupsAndRows.group], groupsAndRows.rows));
  const viewer = createViewer(port, "ko");
  viewer.tabs.open({ location: LOCATION, name: "run.ktf", directoryLocation: "D", directoryName: "D" });
  await viewer.activation;
  return { viewer, port };
}

