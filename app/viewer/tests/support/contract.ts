import { readFileSync } from "node:fs";

export function readContract(name: string): unknown {
  const url = new URL(`../../fixtures/ipc/${name}.json`, import.meta.url);
  return JSON.parse(readFileSync(url, "utf8"));
}
