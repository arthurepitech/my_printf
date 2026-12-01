import { describe, expect, it } from "vitest";
import { argumentSlots, parseFormat } from "../../src/core/format";
import { defaultText, parseArgument } from "../../src/core/inputs";
import { muslNotes, referenceVerdict, usesBonus, type MuslNote } from "../../src/core/musl";

const slotOf = (format: string) => {
  const slot = argumentSlots(parseFormat(format))[0];
  if (slot === undefined) throw new Error(`no slot in ${format}`);
  return slot;
};
const parse = (format: string, text: string, isNull = false) => parseArgument(slotOf(format), { text, isNull });

describe("parseArgument", () => {
  it("reads integers in decimal, hexadecimal and as characters", () => {
    expect(parse("%d", "-42")).toEqual({ ok: true, value: { kind: "integer", type: "int", value: -42n } });
    expect(parse("%x", "0xff")).toEqual({ ok: true, value: { kind: "integer", type: "unsigned", value: 255n } });
    expect(parse("%d", "'A'")).toEqual({ ok: true, value: { kind: "integer", type: "int", value: 65n } });
  });

  it("refuses what does not fit or is not a number", () => {
    expect(parse("%d", "4294967296").ok).toBe(false);
    expect(parse("%lld", "9223372036854775808").ok).toBe(true);
    expect(parse("%d", "twelve").ok).toBe(false);
  });

  it("reads floating point specials", () => {
    const inf = parse("%f", "inf");
    expect(inf.ok && inf.value.kind === "double" && inf.value.bits).toBe(0x7ff0_0000_0000_0000n);
    const nan = parse("%f", "-nan");
    expect(nan.ok && nan.value.kind === "double" && nan.value.bits >> 63n).toBe(1n);
    expect(parse("%f", "abc").ok).toBe(false);
  });

  it("handles characters, strings and NULL", () => {
    expect(parse("%c", "x")).toEqual({ ok: true, value: { kind: "integer", type: "int", value: 120n } });
    expect(parse("%c", "€").ok).toBe(false);
    expect(parse("%lc", "€")).toEqual({ ok: true, value: { kind: "integer", type: "wint_t", value: 0x20acn } });
    expect(parse("%s", "", true)).toEqual({ ok: true, value: { kind: "string", bytes: null, terminated: true } });
    expect(parse("%s", "€").ok).toBe(false);
    expect(parse("%p", "NULL")).toEqual({ ok: true, value: { kind: "pointer", value: 0n } });
  });

  it("gives every slot a usable default", () => {
    for (const format of ["%d", "%u", "%f", "%Lf", "%s", "%ls", "%c", "%lc", "%p", "%n", "%*d"])
      expect(parseArgument(slotOf(format), { text: defaultText(slotOf(format)), isNull: false }).ok).toBe(true);
  });
});

describe("muslNotes", () => {
  const full = (format: string, texts: string[], nulls: boolean[] = []): MuslNote[] => {
    const segments = parseFormat(format);
    const slots = argumentSlots(segments);
    const values = slots.map((slot, index) => {
      const parsed = parseArgument(slot, { text: texts[index] ?? "", isNull: nulls[index] ?? false });
      if (!parsed.ok) throw new Error(parsed.error);
      return parsed.value;
    });
    return muslNotes(segments, slots, values);
  };
  const notes = (format: string, texts: string[], nulls: boolean[] = []) => full(format, texts, nulls).map((note) => note.text);

  it("says where musl prints something else than glibc", () => {
    expect(notes("%p", ["NULL"]).join()).toContain("(nil)");
    expect(notes("%b", ["5"]).join()).toContain("%b");
    expect(notes("%y", []).join()).toContain("unknown");
    expect(notes("%a", ["5e-324"]).join()).toContain("subnormal");
    expect(notes("%f", ["nan"]).join()).toContain("nan");
  });

  it("stays quiet when both agree", () => {
    expect(notes("%d %s %.2f", ["1", "x", "2.5"])).toEqual([]);
  });

  it("tells what musl lacks from what it prints otherwise", () => {
    expect(full("%b", ["5"]).map((note) => note.kind)).toEqual(["unsupported"]);
    expect(full("%p", ["NULL"]).map((note) => note.kind)).toEqual(["differs"]);
    expect(full("%f", ["nan"]).map((note) => note.kind)).toEqual(["info"]);
  });
});

describe("referenceVerdict", () => {
  const note = (kind: MuslNote["kind"]): MuslNote => ({ spec: "%b", kind, text: "" });

  it("never calls a difference a fault where musl is no reference", () => {
    expect(referenceVerdict(false, [note("unsupported"), note("differs")])).toBe("no-reference");
    expect(referenceVerdict(false, [note("differs")])).toBe("expected");
  });

  it("keeps identical and plain differences as they are", () => {
    expect(referenceVerdict(true, [note("unsupported")])).toBe("same");
    expect(referenceVerdict(false, [note("info")])).toBe("diff");
    expect(referenceVerdict(false, [])).toBe("diff");
  });
});

describe("usesBonus", () => {
  it("finds %b, %B, %S and %C, the bonuses of the subject", () => {
    for (const format of ["%b", "%#B", "%5S", "%C"]) expect(usesBonus(parseFormat(format))).toBe(true);
  });

  it("leaves the core conversions and their wide forms alone", () => {
    expect(usesBonus(parseFormat("%d %ls %lc %s %%"))).toBe(false);
    expect(usesBonus(parseFormat("100%"))).toBe(false);
  });
});
