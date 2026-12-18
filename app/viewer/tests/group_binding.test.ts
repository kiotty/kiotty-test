import assert from "node:assert/strict";
import { test } from "node:test";
import { buildAppScreen } from "../src/presentation/viewModel/app_view_model.ts";
import * as groups from "../src/presentation/viewModel/group_actions.ts";
import {
  keyGesture,
  LongPress,
  pointerGesture,
  runGesture,
} from "../src/presentation/view/group_binding.ts";
import { openedViewer } from "./support/viewer.ts";

const click = { type: "click", button: 0, ctrlKey: false, metaKey: false };
const key = { key: "Enter", ctrlKey: false, metaKey: false, altKey: false };

test("UT-97 mouse buttons and keys pick the gesture", () => {
  assert.equal(pointerGesture(click), "OPEN");
  assert.equal(pointerGesture({ ...click, ctrlKey: true }), "NEW_TAB");
  assert.equal(pointerGesture({ ...click, type: "auxclick", button: 1 }), "NEW_TAB");
  assert.equal(pointerGesture({ ...click, type: "auxclick", button: 2 }), null);
  assert.equal(pointerGesture({ ...click, type: "contextmenu", button: 2 }), "MENU");
  assert.equal(pointerGesture({ ...click, type: "mouseup", button: 3 }), "BACK");
  assert.equal(keyGesture(key, true), "OPEN");
  assert.equal(keyGesture({ ...key, ctrlKey: true }, true), "NEW_TAB");
  assert.equal(keyGesture(key, false), null);
  assert.equal(keyGesture({ ...key, key: "ArrowLeft", altKey: true }, false), "BACK");
});

test("UT-97 a long press opens the menu and moving cancels it", () => {
  const timers: Array<{ run: () => void; milliseconds: number; isCancelled: boolean }> = [];
  const press = new LongPress((run, milliseconds) => {
    const timer = { run, milliseconds, isCancelled: false };
    timers.push(timer);
    return () => {
      timer.isCancelled = true;
    };
  });
  let opened = 0;
  press.start(10, 10, () => opened++);
  assert.equal(timers[0]?.milliseconds, 500);
  timers[0]?.run();
  assert.equal(opened, 1);
  assert.ok(press.takeFired());
  assert.ok(!press.takeFired());
  press.start(10, 10, () => opened++);
  press.move(13, 12);
  assert.equal(timers[1]?.isCancelled, false);
  press.move(40, 10);
  assert.equal(timers[1]?.isCancelled, true);
});

class FakeHistory {
  state: unknown = null;
  readonly calls: string[] = [];
  pushState(state: unknown): void {
    this.state = state;
    this.calls.push("push");
  }
  back(): void {
    this.state = null;
    this.calls.push("back");
  }
}

const target = { groupId: "T2", status: "ALL" as const, x: 5, y: 6, scroll: 0 };

test("UT-97 gestures open the detail, a group tab or the menu, and go back", async () => {
  const { viewer } = await openedViewer();
  const history = new FakeHistory();
  runGesture(viewer, "OPEN", target, history);
  assert.equal(buildAppScreen(viewer).detail?.groupId, "T2");
  assert.deepEqual(history.calls, ["push"]);
  runGesture(viewer, "BACK", target, history);
  assert.deepEqual(history.calls, ["push", "back"]);
  assert.ok(groups.isInDetail(viewer));
  // The browser answers history.back() with popstate, whose handler goes back.
  groups.goBack(viewer);
  assert.equal(buildAppScreen(viewer).detail, null);
  runGesture(viewer, "MENU", target, history);
  assert.deepEqual(buildAppScreen(viewer).groupMenu?.items.map((item) => item.label), [
    "열기",
    "새 탭에서 열기",
    "실패만 새 탭에서 열기",
  ]);
  groups.chooseMenuItem(viewer, "FAILED_TAB");
  await viewer.activation;
  const screen = buildAppScreen(viewer);
  assert.equal(screen.groupMenu, null);
  assert.equal(screen.tabs.length, 2);
  assert.equal(screen.detail?.statuses.find((item) => item.isOn)?.status, "FAIL");
  runGesture(viewer, "BACK", target, history);
  assert.notEqual(buildAppScreen(viewer).detail, null);
});
