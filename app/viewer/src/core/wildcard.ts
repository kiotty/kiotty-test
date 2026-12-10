const SPECIAL = /[.*+?^${}()|[\]\\]/g;

export type Matcher = (text: string) => boolean;

export function compileWildcard(pattern: string): Matcher {
  const escaped = pattern.replace(SPECIAL, (letter) => {
    if (letter === "*") {
      return ".*";
    }
    return letter === "?" ? "." : `\\${letter}`;
  });
  const expression = new RegExp(`^${escaped}$`, "su");
  return (text) => expression.test(text);
}
