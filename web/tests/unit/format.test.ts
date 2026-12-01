import { describe, expect, it } from "vitest";
import { argumentSlots, entersSecondMode, isKnown, parseFormat, parseSpec } from "../../src/core/format";

describe("parseSpec", () => {
  it("reads every part in order", () => {
    const spec = parseSpec("%-08.3Lf", 0);
    expect(spec.flags).toBe("-0");
    expect(spec.width).toEqual({ kind: "number", value: 8, overflow: false });
    expect(spec.precision).toEqual({ kind: "number", value: 3, overflow: false });
    expect(spec.length).toBe("L");
    expect(spec.conversion).toBe("f");
    expect(spec.parts.map((part) => part.kind)).toEqual(["percent", "flags", "width", "precision", "length", "conversion"]);
  });

  it("reads a point alone as precision zero", () => {
    expect(parseSpec("%.f", 0).precision).toEqual({ kind: "number", value: 0, overflow: false });
  });

  it("takes stars from the arguments", () => {
    const spec = parseSpec("%*.*d", 0);
    expect(spec.width.kind).toBe("star");
    expect(spec.precision.kind).toBe("star");
  });

  it("reads the digit after a star as the conversion, like glibc", () => {
    expect(parseSpec("%*5d", 0).conversion).toBe("5");
  });

  it("reads one length modifier only", () => {
    const spec = parseSpec("%hld", 0);
    expect(spec.length).toBe("h");
    expect(spec.conversion).toBe("l");
    expect(isKnown(spec)).toBe(false);
  });

  it("flags oversized numbers and bad bit widths", () => {
    expect(parseSpec("%2147483648d", 0).width).toMatchObject({ kind: "number", overflow: true });
    expect(parseSpec("%w3d", 0).badLength).toBe(true);
    expect(parseSpec("%w16d", 0).badLength).toBe(false);
  });

  it("leaves an unfinished specification without conversion", () => {
    const spec = parseSpec("abc%-5", 3);
    expect(spec.conversion).toBe("");
    expect(spec.end).toBe(6);
  });
});

describe("parseFormat", () => {
  it("splits text and specifications", () => {
    const segments = parseFormat("a%db%%c");
    expect(segments.map((segment) => (segment.kind === "text" ? segment.text : segment.spec.text))).toEqual(["a", "%d", "b", "%%", "c"]);
  });

  it("knows when glibc switches to its second parser", () => {
    expect(entersSecondMode(parseSpec("%y", 0))).toBe(true);
    expect(entersSecondMode(parseSpec("%hf", 0))).toBe(true);
    expect(entersSecondMode(parseSpec("%hd", 0))).toBe(false);
  });
});

describe("argumentSlots", () => {
  const types = (format: string) => argumentSlots(parseFormat(format)).map((slot) => `${slot.role}:${slot.type}`);

  it("lists stars before the value", () => {
    expect(types("%*.*f")).toEqual(["width:int", "precision:int", "value:double"]);
  });

  it("follows the length modifiers, with wasm32 sizes", () => {
    expect(types("%hhd%lu%lld%zu%jd%Lf%llf%jf")).toEqual([
      "value:int",
      "value:unsigned long",
      "value:long long",
      "value:size_t",
      "value:intmax_t",
      "value:long double",
      "value:long double",
      "value:long double",
    ]);
  });

  it("turns c and s wide with l, C and S", () => {
    expect(types("%c%lc%C%s%ls%S")).toEqual(["value:char", "value:wint_t", "value:wint_t", "value:string", "value:wstring", "value:wstring"]);
  });

  it("reads nothing for %%, unknown conversions and bad bit widths", () => {
    expect(types("%%%y%w3d")).toEqual([]);
    expect(types("%*y")).toEqual(["width:int"]);
  });

  it("gives %n the pointed type of its length", () => {
    expect(argumentSlots(parseFormat("%hhn%n%lln")).map((slot) => slot.countType)).toEqual(["signed char", "int", "long long"]);
  });
});
