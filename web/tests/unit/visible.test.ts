import { describe, expect, it } from "vitest";
import { compareResults, differingRange } from "../../src/core/compare";
import type { RunResult } from "../../src/core/runtime";
import { latin1 } from "../../src/core/values";
import { escapeText, unescapeText, visibleTokens } from "../../src/core/visible";

describe("visibleTokens", () => {
  it("shows invisible bytes", () => {
    const tokens = visibleTokens(latin1("a b\t\n\u0000éz"));
    expect(tokens.map((token) => [token.kind, token.text])).toEqual([
      ["text", "a"],
      ["space", "·"],
      ["text", "b"],
      ["tab", "→"],
      ["newline", "↵"],
      ["nul", "␀"],
      ["byte", "\\xe9"],
      ["text", "z"],
    ]);
  });

  it("keeps byte positions", () => {
    expect(visibleTokens(latin1("ab cd")).map((token) => token.index)).toEqual([0, 2, 3]);
  });
});

describe("escapes", () => {
  it("round trips what a visitor types", () => {
    expect(unescapeText("a\\n\\t\\x41\\\\")).toBe("a\n\tA\\");
    expect(escapeText("a\n\tA\\\u0001")).toBe("a\\n\\tA\\\\\\x01");
    expect(unescapeText(escapeText("[%5s]\n"))).toBe("[%5s]\n");
  });
});

describe("compareResults", () => {
  const result = (text: string, returned = text.length): RunResult => ({ returned, errno: null, output: latin1(text), counts: [] });

  it("needs bytes, return value and counts to match, not errno", () => {
    expect(compareResults(result("abc"), result("abc")).identical).toBe(true);
    expect(compareResults(result("abc"), result("abd")).sameBytes).toBe(false);
    expect(compareResults(result("abc", 3), result("abc", 4)).sameReturn).toBe(false);
    expect(compareResults({ ...result("a"), errno: "EINVAL" }, result("a")).identical).toBe(true);
    expect(compareResults({ ...result("a"), counts: [1n] }, result("a")).sameCounts).toBe(false);
  });

  it("finds the differing middle", () => {
    expect(differingRange(latin1("[1.00]"), latin1("[1.0]"))).toEqual({ start: 4, endA: 5, endB: 4 });
    expect(differingRange(latin1("same"), latin1("same"))).toBeNull();
  });
});
