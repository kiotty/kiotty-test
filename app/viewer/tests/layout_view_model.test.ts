import assert from "node:assert/strict";
import { test } from "node:test";
import { moveDirectory } from "../src/presentation/viewModel/directory_actions.ts";
import { LayoutViewModel, layoutOf } from "../src/presentation/viewModel/layout_view_model.ts";
import { keyMove, ReorderDrag } from "../src/presentation/viewModel/reorder_drag.ts";
import { createViewer } from "../src/presentation/viewModel/viewer.ts";
import { FakePort } from "./support/fake_port.ts";

test("UT-60 window width picks the layout and a coarse pointer turns on touch rules", () => {
  const layouts = [1280, 900, 899, 600, 599, 390].map(layoutOf);
  assert.deepEqual(layouts, ["WIDE", "WIDE", "MEDIUM", "MEDIUM", "NARROW", "NARROW"]);
  const layout = new LayoutViewModel();
  assert.equal(layout.screen.isTouch, false);
  layout.point("COARSE");
  assert.equal(layout.screen.isTouch, true);
});

test("UT-60 dropping B on A moves it once and a cancelled drag moves nothing", async () => {
  const port = new FakePort();
  const viewer = createViewer(port, "ko");
  const drag = new ReorderDrag();
  drag.start(1, 7);
  drag.over(7, 0);
  await moveDirectory(viewer, drag.finish(7));
  assert.deepEqual(port.calls, ["moveDirectory(1, 0)"]);
  drag.start(1, 8);
  drag.over(8, 0);
  drag.cancel(8);
  await moveDirectory(viewer, drag.finish(8));
  assert.deepEqual(port.calls, ["moveDirectory(1, 0)"]);
});

test("UT-60 Alt+Up on C twice moves it to the top one step at a time", async () => {
  const port = new FakePort();
  const viewer = createViewer(port, "ko");
  await moveDirectory(viewer, keyMove(2, "UP", 3));
  await moveDirectory(viewer, keyMove(1, "UP", 3));
  assert.equal(keyMove(0, "UP", 3), null);
  assert.deepEqual(port.calls, ["moveDirectory(2, 1)", "moveDirectory(1, 0)"]);
});
