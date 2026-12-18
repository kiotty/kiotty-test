import assert from "node:assert/strict";
import { test } from "node:test";
import { buildAppScreen } from "../src/presentation/viewModel/app_view_model.ts";
import { setQuery } from "../src/presentation/viewModel/run_actions.ts";
import * as groups from "../src/presentation/viewModel/group_actions.ts";
import { receiveChanged } from "../src/presentation/viewModel/run_actions.ts";
import type { Viewer } from "../src/presentation/viewModel/viewer.ts";
import { snapshotOf } from "./support/cases.ts";
import { testRow } from "./support/rows.ts";
import { LOCATION, openedViewer } from "./support/viewer.ts";

const detailOf = (viewer: Viewer) => buildAppScreen(viewer).detail;
const caseNames = (viewer: Viewer) => detailOf(viewer)?.rows.map((row) => row.axisValues.join(","));

test("UT-94 the detail screen filters cases and back gives the table its state again", async () => {
  const { viewer } = await openedViewer();
  setQuery(viewer, "T*");
  viewer.filters.setStatus(LOCATION, "FAIL");
  assert.ok(groups.openGroup(viewer, "T2", "ALL", 120));
  assert.equal(detailOf(viewer)?.rows.length, 6);
  assert.equal(detailOf(viewer)?.backText, "← 뒤로");
  groups.setAxisValue(viewer, 1, 2);
  assert.deepEqual(caseNames(viewer), ["A,r", "B,r"]);
  groups.setDetailQuery(viewer, "B,*");
  assert.deepEqual(caseNames(viewer), ["B,r"]);
  groups.setAxisValue(viewer, 1, -1);
  assert.deepEqual(caseNames(viewer), ["B,p", "B,q", "B,r"]);
  const naLines = () => (detailOf(viewer)?.rows ?? []).flatMap((row) => row.steps).filter((line) => line.color === "na");
  assert.equal(naLines().length, 0);
  groups.setHideNotApplicable(viewer, false);
  assert.deepEqual(naLines().map((line) => line.isHeader), [true, false]);
  assert.ok(groups.goBack(viewer));
  assert.equal(detailOf(viewer), null);
  assert.equal(viewer.pendingScroll, 120);
  assert.deepEqual([viewer.filters.filterOf(LOCATION).query, viewer.filters.filterOf(LOCATION).status], ["T*", "FAIL"]);
  groups.openGroup(viewer, "T2", "FAIL");
  assert.equal(detailOf(viewer)?.statuses.find((item) => item.isOn)?.status, "FAIL");
  assert.deepEqual(caseNames(viewer), ["B,q"]);
  groups.setDetailQuery(viewer, "C,*");
  assert.equal(detailOf(viewer)?.emptyText, "맞는 케이스가 없습니다.");
});

test("UT-94 a new run without the group sends the tab back to its table", async () => {
  const { viewer } = await openedViewer();
  groups.openGroup(viewer, "T2", "ALL", 30);
  const rows = [{ ...testRow(0, "OTHER", "other", []), status: "SUCCESS" as const }];
  const snapshot = snapshotOf(LOCATION, [], rows);
  receiveChanged(viewer, { location: LOCATION, caseGroups: [], rows, summary: snapshot.summary });
  assert.equal(detailOf(viewer), null);
  assert.equal(viewer.pendingScroll, 30);
});
