import assert from "node:assert/strict";
import { test } from "node:test";
import { addDirectory } from "../src/presentation/viewModel/directory_actions.ts";
import { lastSegment, TreeViewModel } from "../src/presentation/viewModel/tree_view_model.ts";
import { createViewer } from "../src/presentation/viewModel/viewer.ts";
import { FakePort } from "./support/fake_port.ts";
import { directory } from "./support/tree.ts";

const TREE = {
  directories: [
    directory("a", ["ALL_PASSED", "HAS_FAILURE", "RUNNING"]),
    directory("b", ["RUNNING", "ALL_PASSED"]),
    directory("c", ["ALL_PASSED", "ALL_PASSED"]),
    directory("d", ["UNKNOWN"]),
    directory("e", []),
    directory("f", [], { code: "DIRECTORY_NOT_FOUND" }),
  ],
};

test("UT-61 directory dots gather file states and errors replace the dot", () => {
  const tree = new TreeViewModel();
  tree.setTree(TREE);
  const nodes = tree.build("ko", null);
  assert.deepEqual(nodes.map((node) => node.color), ["red", "black", "blue", "gray", "gray", null]);
  assert.equal(nodes[5]?.errorText, "디렉토리를 찾을 수 없습니다");
  assert.equal(nodes[4]?.emptyText, "테스트 파일이 없습니다.");
});

test("UT-61 picking a directory again expands and highlights it once", async () => {
  const port = new FakePort();
  port.added = { result: "DUPLICATE", index: 2 };
  const viewer = createViewer(port, "ko");
  port.tree = TREE;
  viewer.tree.setTree(TREE);
  await addDirectory(viewer);
  const first = viewer.tree.build("ko", null);
  const highlighted = first.filter((node) => node.isHighlighted).map((node) => node.index);
  assert.deepEqual(highlighted, [2]);
  assert.ok(first[2]?.isExpanded);
  assert.ok(port.calls.includes("setExpanded(2, EXPANDED)"));
  assert.ok(viewer.tree.build("ko", null).every((node) => !node.isHighlighted));
});

test("UT-61 directory names are the last piece of the path", () => {
  assert.equal(lastSegment("D:\\repo\\watch"), "watch");
  assert.equal(lastSegment("/storage/emulated/0/Documents/sensor-hal/"), "sensor-hal");
  assert.equal(lastSegment(""), "");
});
