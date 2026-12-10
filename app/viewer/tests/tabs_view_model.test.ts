import assert from "node:assert/strict";
import { test } from "node:test";
import { type TabSource, TabsViewModel } from "../src/presentation/viewModel/tabs_view_model.ts";

function source(directory: string, name: string): TabSource {
  const location = `${directory}/${name}`;
  return { location, name, directoryLocation: directory, directoryName: directory };
}

const texts = (tabs: TabsViewModel) => tabs.labels().map((label) => label.text);

test("UT-57 tabs are told apart by path and named with the directory on a clash", () => {
  const notified: Array<string | null> = [];
  const tabs = new TabsViewModel((location) => notified.push(location));
  tabs.open(source("A", "x.ktf"));
  tabs.open(source("A", "x.ktf"));
  assert.deepEqual(texts(tabs), ["x.ktf"]);
  assert.equal(tabs.active?.location, "A/x.ktf");
  tabs.open(source("B", "x.ktf"));
  assert.deepEqual(texts(tabs), ["x.ktf · A", "x.ktf · B"]);
  tabs.open(source("A", "y.ktf"));
  notified.length = 0;
  tabs.close("A/y.ktf");
  assert.equal(tabs.active?.location, "B/x.ktf");
  assert.deepEqual(notified, ["B/x.ktf"]);
  tabs.close("B/x.ktf");
  assert.deepEqual(texts(tabs), ["x.ktf"]);
});
