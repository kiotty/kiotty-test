import type { DirectoryValue, ErrorValue, FileState } from "../../src/infra/ipc_values.ts";

export function directory(name: string, states: FileState[], error?: ErrorValue): DirectoryValue {
  return {
    location: name,
    displayName: `D:/work/${name}`,
    isExpanded: false,
    error: error ?? null,
    files: states.map((state, at) => ({
      location: `${name}/f${at}.ktf`,
      name: `f${at}.ktf`,
      size: 8,
      modifiedMilliseconds: 0,
      state,
    })),
  };
}
