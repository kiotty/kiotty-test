import assert from "node:assert/strict";
import { test } from "node:test";
import { buildAppScreen } from "../src/presentation/viewModel/app_view_model.ts";
import { closeTab, confirmDelete, selectTab } from "../src/presentation/viewModel/file_actions.ts";
import * as groups from "../src/presentation/viewModel/group_actions.ts";
import { openedViewer } from "./support/viewer.ts";

test("UT-96 a group tab opens once, activates its file and closes with the file", async () => {
  const { viewer, port } = await openedViewer();
  const fileKey = "D/run.ktf";
  groups.openGroupTab(viewer, "T2", "ALL");
  await viewer.activation;
  let tabs = buildAppScreen(viewer).tabs;
  assert.deepEqual(tabs.map((tab) => [tab.kindText, tab.text, tab.isActive]), [
    [null, "run.ktf", false],
    ["묶음", "T2 · run.ktf", true],
  ]);
  assert.equal(buildAppScreen(viewer).detail?.backText, null);
  const groupKey = tabs[1]?.key ?? "";
  selectTab(viewer, fileKey);
  groups.openGroupTab(viewer, "T2", "FAIL");
  await viewer.activation;
  tabs = buildAppScreen(viewer).tabs;
  assert.equal(tabs.length, 2);
  assert.equal(tabs[1]?.isActive, true);
  const activations = port.calls.filter((call) => call === "activateFile(D/run.ktf)");
  assert.equal(activations.length, 4);
  closeTab(viewer, fileKey);
  await viewer.activation;
  assert.deepEqual(buildAppScreen(viewer).tabs.map((tab) => tab.key), [groupKey]);
  assert.notEqual(viewer.table.runOf("D/run.ktf"), null);
  viewer.dialog.ask({ location: "D/run.ktf", name: "run.ktf", isRunning: false });
  await confirmDelete(viewer);
  assert.deepEqual(buildAppScreen(viewer).tabs, []);
});
