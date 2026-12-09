export const MAX_TEXT_LENGTH = 65536;
export const MAX_LIST_LENGTH = 100000;

const LONE_SURROGATE = /[\uD800-\uDBFF](?![\uDC00-\uDFFF])|(?<![\uD800-\uDBFF])[\uDC00-\uDFFF]/;

export class JsonError extends Error {}

export type Fields = Readonly<Record<string, unknown>>;

export function readFields(value: unknown): Fields {
  if (typeof value !== "object" || value === null || Array.isArray(value)) {
    throw new JsonError("object");
  }
  return value as Fields;
}

export function readText(value: unknown): string {
  if (typeof value !== "string" || value.length > MAX_TEXT_LENGTH) {
    throw new JsonError("text");
  }
  if (LONE_SURROGATE.test(value)) {
    throw new JsonError("text");
  }
  return value;
}

export function readInteger(value: unknown): number {
  if (typeof value !== "number" || !Number.isSafeInteger(value)) {
    throw new JsonError("integer");
  }
  return value;
}

export function readFlag(value: unknown): boolean {
  if (typeof value !== "boolean") {
    throw new JsonError("flag");
  }
  return value;
}

export function readList<Value>(value: unknown, readItem: (item: unknown) => Value): Value[] {
  if (!Array.isArray(value) || value.length > MAX_LIST_LENGTH) {
    throw new JsonError("list");
  }
  return value.map(readItem);
}

export function readChoice<Choice extends string>(
  value: unknown,
  choices: readonly Choice[],
): Choice {
  const found = choices.find((choice) => choice === value);
  if (found === undefined) {
    throw new JsonError("choice");
  }
  return found;
}

export function readOptional<Value>(
  value: unknown,
  readValue: (item: unknown) => Value,
): Value | null {
  return value === null || value === undefined ? null : readValue(value);
}
