type TokenKind = "text" | "space" | "tab" | "newline" | "nul" | "byte";

export interface Token {
  text: string;
  kind: TokenKind;
  /** Read by screen readers instead of the symbol. */
  label?: string;
  /** Index of the first byte of the token in the output. */
  index: number;
  length: number;
}

const SYMBOLS: Partial<Record<number, { text: string; kind: TokenKind; label: string }>> = {
  0x20: { text: "·", kind: "space", label: "space" },
  0x09: { text: "→", kind: "tab", label: "tab" },
  0x0a: { text: "↵", kind: "newline", label: "newline" },
  0x00: { text: "␀", kind: "nul", label: "zero byte" },
};

/**
 * Output bytes as readable tokens: spaces, tabs, newlines and zero bytes
 * get a visible symbol, other control or non-ASCII bytes their hex value.
 */
export function visibleTokens(bytes: Uint8Array, limit = Number.POSITIVE_INFINITY): Token[] {
  const tokens: Token[] = [];
  let run = "";
  let runStart = 0;
  const flush = (end: number): void => {
    if (run !== "") tokens.push({ text: run, kind: "text", index: runStart, length: end - runStart });
    run = "";
  };
  const count = Math.min(bytes.length, limit);
  for (let i = 0; i < count; i++) {
    const byte = bytes[i] ?? 0;
    const symbol = SYMBOLS[byte];
    if (symbol !== undefined) {
      flush(i);
      tokens.push({ ...symbol, index: i, length: 1 });
    } else if (byte < 0x20 || byte >= 0x7f) {
      flush(i);
      tokens.push({ text: `\\x${byte.toString(16).padStart(2, "0")}`, kind: "byte", label: `byte ${byte}`, index: i, length: 1 });
    } else {
      if (run === "") runStart = i;
      run += String.fromCharCode(byte);
    }
  }
  flush(count);
  return tokens;
}

/** A format or argument written for display: escapes for the invisible. */
export function escapeText(text: string): string {
  return text
    .replaceAll("\\", "\\\\")
    .replaceAll("\n", "\\n")
    .replaceAll("\t", "\\t")
    .replace(/[\u0000-\u001f\u007f-\u00ff]/g, (c) => `\\x${c.charCodeAt(0).toString(16).padStart(2, "0")}`);
}

/** Reads \n, \t, \\, \" and \xNN typed by a visitor; other text is kept as it is. */
export function unescapeText(text: string): string {
  return text.replace(/\\(x[0-9a-fA-F]{2}|[nt"\\0])/g, (_, code: string) => {
    if (code === "n") return "\n";
    if (code === "t") return "\t";
    if (code === "0") return "\0";
    if (code.startsWith("x")) return String.fromCharCode(Number.parseInt(code.slice(1), 16));
    return code;
  });
}
