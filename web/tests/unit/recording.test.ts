import { describe, expect, it } from "vitest";
import { buildLibrary, recordingStatus, type CasesDocument, type NativeDocument, type ReferenceDocument } from "../../src/core/library";
import { caseOutcome, recordingText, shortCommit, summaryText, tally } from "../../src/core/outcome";
import type { RunResult } from "../../src/core/runtime";
import { latin1 } from "../../src/core/values";

const COMMIT = "0123456789abcdef0123456789abcdef01234567";
const machine = { os: "Debian GNU/Linux 13 (trixie)", libc: "glibc 2.41", arch: "x86_64", cpu: "x86-64 processor" };

const cases: CasesDocument = {
  groups: [
    {
      id: "g",
      title: "Group",
      summary: "",
      cases: [
        { id: "live", format: "[%d]", args: [["int", "42"]] },
        { id: "hex", format: "[%La]", args: [["long double", "1.0L"]], native: "WebAssembly has no x87 80 bit long double" },
      ],
    },
  ],
};

const reference: ReferenceDocument = {
  library: "glibc 2.41",
  machine: "x86_64",
  cases: {
    "g/live": { args: [{ type: "int", value: "42" }], snprintf: { returned: 4, errno: null, output: "[42]", counts: [] } },
    "g/hex": { args: [{ type: "long double", bits: "3fff8000000000000000" }], snprintf: { returned: 8, errno: null, output: "[0x8p-3]", counts: [] } },
  },
};

function recording(output: string, commit = COMMIT): NativeDocument {
  return { commit, machine, cases: { "g/hex": { snprintf: { returned: output.length, errno: null, output, counts: [] } } } };
}

const liveResult = (text: string): RunResult => ({ returned: text.length, errno: null, output: latin1(text), counts: [] });
const outcomes = (native: NativeDocument | null, build: string) =>
  buildLibrary(cases, reference, native, build).flatMap((group) => group.cases).map((item) => caseOutcome(item, () => liveResult("[42]")));

describe("recordingStatus", () => {
  it("trusts a recording of the commit being built only", () => {
    expect(recordingStatus(recording("[0x8p-3]"), COMMIT).kind).toBe("current");
    expect(recordingStatus(recording("[0x8p-3]"), "fedcba9876543210fedcba9876543210fedcba98").kind).toBe("stale");
    expect(recordingStatus(recording("[0x8p-3]", `${COMMIT}-dirty`), `${COMMIT}-dirty`).kind).toBe("stale");
    expect(recordingStatus(recording("[0x8p-3]", ""), "").kind).toBe("stale");
    expect(recordingStatus(null, COMMIT).kind).toBe("missing");
  });
});

describe("buildLibrary with the x86-64 recording", () => {
  it("attaches the recorded result to the cases WebAssembly cannot run", () => {
    const [live, hex] = buildLibrary(cases, reference, recording("[0x8p-3]"), COMMIT)[0]?.cases ?? [];
    expect(live?.native).toBeNull();
    expect(hex?.native?.reason).toBe("WebAssembly has no x87 80 bit long double");
    expect(hex?.native?.recording).toMatchObject({ kind: "current", commit: COMMIT, result: { returned: 8, output: latin1("[0x8p-3]") } });
  });

  it("marks a case missing from the recording as missing", () => {
    const empty: NativeDocument = { commit: COMMIT, machine, cases: {} };
    expect(buildLibrary(cases, reference, empty, COMMIT)[0]?.cases[1]?.native?.recording.kind).toBe("missing");
  });
});

describe("caseOutcome", () => {
  it("runs live cases and compares recorded ones with glibc", () => {
    const [live, hex] = outcomes(recording("[0x8p-3]"), COMMIT);
    expect(live).toMatchObject({ kind: "same", source: "live" });
    expect(hex).toMatchObject({ kind: "same", source: "recorded", commit: COMMIT });
  });

  it("reports a recorded difference like a live one", () => {
    expect(outcomes(recording("[0x1p+0]"), COMMIT)[1]).toMatchObject({ kind: "diff", source: "recorded" });
  });

  it("never calls a stale or missing recording identical", () => {
    expect(outcomes(recording("[0x8p-3]", "fedcba9876543210fedcba9876543210fedcba98"), COMMIT)[1]).toMatchObject({ kind: "unverified", recording: { kind: "stale" } });
    expect(outcomes(null, COMMIT)[1]).toMatchObject({ kind: "unverified", recording: { kind: "missing" } });
  });
});

describe("summaryText and recordingText", () => {
  it("counts live and recorded cases separately", () => {
    const count = tally(outcomes(recording("[0x8p-3]"), COMMIT));
    expect(summaryText(count, recordingStatus(recording("[0x8p-3]"), COMMIT), 12)).toBe(
      "2 of 2 cases identical to glibc: 1 run live in this tab in 12 ms, 1 from the x86-64 recording of this commit (0123456).",
    );
  });

  it("says what is not verified, and why", () => {
    expect(summaryText(tally(outcomes(null, COMMIT)), recordingStatus(null, COMMIT), 3)).toBe(
      "1 of 2 cases identical to glibc: 1 run live in this tab in 3 ms. 1 more are not verified: this build has no x86-64 recording.",
    );
    const stale = recording("[0x8p-3]", "fedcba9876543210fedcba9876543210fedcba98");
    expect(summaryText(tally(outcomes(stale, COMMIT)), recordingStatus(stale, COMMIT), 3)).toContain("the x86-64 recording is from commit fedcba9, not this build (0123456)");
  });

  it("puts differences first", () => {
    const wrong = recording("[0x1p+0]");
    expect(summaryText(tally(outcomes(wrong, COMMIT)), recordingStatus(wrong, COMMIT), 5)).toMatch(/^1 of 2 cases differ from glibc/);
  });

  it("describes the recording and the machine", () => {
    expect(recordingText(recordingStatus(recording("[0x8p-3]"), COMMIT), 9)).toBe(
      "The 9 cases WebAssembly cannot run come from my_printf run on x86-64 for this commit (0123456): Debian GNU/Linux 13 (trixie), glibc 2.41, x86_64.",
    );
    expect(recordingText(recordingStatus(null, COMMIT), 9)).toContain("no x86-64 recording");
  });

  it("shortens commits the way people read them", () => {
    expect(shortCommit(COMMIT)).toBe("0123456");
    expect(shortCommit(`${COMMIT}-dirty`)).toBe("0123456-dirty");
    expect(shortCommit("")).toBe("unknown");
  });
});
