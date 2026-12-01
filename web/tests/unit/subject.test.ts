import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { importsSummary, parseAllowed, parseFunctions, subjectCheck } from "../../src/core/subject";

const COMMIT = "0123456789abcdef0123456789abcdef01234567";

/** What ci/check-functions.sh writes for a compliant build. */
function document(overrides: Record<string, unknown> = {}): Record<string, unknown> {
  return {
    commit: COMMIT,
    runner: { os: "Debian GNU/Linux 13 (trixie)", image: "debian:trixie-slim@sha256:8aa5", compiler: "cc (Debian 14.2.0-19) 14.2.0", arch: "x86_64" },
    allowed: ["va_start", "va_end", "va_arg", "malloc", "free", "write"],
    libraries: [
      { name: "libmy.a", imports: [{ name: "write", verdict: "authorized" }], startup: [] },
      { name: "bonus/libmy.a", imports: [{ name: "write", verdict: "authorized" }], startup: ["_GLOBAL_OFFSET_TABLE_"] },
    ],
    va_copy: [],
    makefile: { "libmy.a": true, clean: true, fclean: true, all: true, re: true, "bonus/re": true },
    compliant: true,
    ...overrides,
  };
}

describe("parseFunctions", () => {
  it("reads the document of the check", () => {
    const parsed = parseFunctions(document());
    expect(parsed?.libraries.map((library) => library.name)).toEqual(["libmy.a", "bonus/libmy.a"]);
    expect(parsed?.makefile.re).toBe(true);
  });

  it("reads anything malformed as no recording", () => {
    expect(parseFunctions(null)).toBeNull();
    expect(parseFunctions([])).toBeNull();
    expect(parseFunctions(document({ commit: 7 }))).toBeNull();
    expect(parseFunctions(document({ runner: { os: "Linux" } }))).toBeNull();
    expect(parseFunctions(document({ runner: { os: "Linux", compiler: "cc", arch: "x86_64" } }))).toBeNull();
    expect(parseFunctions(document({ libraries: [] }))).toBeNull();
    expect(parseFunctions(document({ libraries: [{ name: "libmy.a", imports: [{ name: "write", verdict: "maybe" }], startup: [] }] }))).toBeNull();
    expect(parseFunctions(document({ va_copy: "none" }))).toBeNull();
    expect(parseFunctions(document({ compliant: "yes" }))).toBeNull();
  });

  it("counts a rule that is not plainly true as broken", () => {
    expect(parseFunctions(document({ makefile: { re: "true" } }))?.makefile.re).toBe(false);
  });
});

describe("subjectCheck", () => {
  it("verifies only a clean check of this very commit", () => {
    expect(subjectCheck(document(), COMMIT).state).toBe("verified");
  });

  it("says when there is no recording", () => {
    expect(subjectCheck(undefined, COMMIT)).toEqual({ state: "missing" });
  });

  it("never verifies another commit, an unknown one or local changes", () => {
    expect(subjectCheck(document(), "fedcba9876543210fedcba9876543210fedcba98").state).toBe("stale");
    expect(subjectCheck(document(), "").state).toBe("stale");
    expect(subjectCheck(document({ commit: `${COMMIT}-dirty` }), `${COMMIT}-dirty`).state).toBe("stale");
  });

  it("fails on a forbidden import, va_copy, a broken rule or the flag alone", () => {
    const forbidden = { name: "libmy.a", imports: [{ name: "memset", verdict: "forbidden" }], startup: [] };
    expect(subjectCheck(document({ libraries: [forbidden] }), COMMIT).state).toBe("failed");
    expect(subjectCheck(document({ va_copy: ["src/engine.c"] }), COMMIT).state).toBe("failed");
    expect(subjectCheck(document({ makefile: { re: false } }), COMMIT).state).toBe("failed");
    expect(subjectCheck(document({ compliant: false }), COMMIT).state).toBe("failed");
  });
});

describe("importsSummary", () => {
  it("counts the imports and the forbidden ones", () => {
    expect(importsSummary({ name: "libmy.a", imports: [{ name: "write", verdict: "authorized" }], startup: [] })).toBe(
      "1 function imported, all authorized by the subject",
    );
    const two = [
      { name: "memset", verdict: "forbidden" as const },
      { name: "write", verdict: "authorized" as const },
    ];
    expect(importsSummary({ name: "libmy.a", imports: two, startup: [] })).toBe("2 functions imported, 1 not authorized by the subject");
  });
});

describe("parseAllowed", () => {
  it("reads the six functions of the subject, comments aside", () => {
    const text = readFileSync(new URL("../../../subject/allowed-functions.txt", import.meta.url), "utf8");
    expect(parseAllowed(text)).toEqual(["va_start", "va_end", "va_arg", "malloc", "free", "write"]);
  });
});
