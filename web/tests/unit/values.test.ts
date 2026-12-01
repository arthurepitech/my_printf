import { describe, expect, it } from "vitest";
import { bitsToDouble, doubleBits, doubleToQuad, fromLatin1, latin1, x87ToQuad } from "../../src/core/values";

const quadOne = 0x3fffn << 112n;

describe("long double conversions", () => {
  it("moves an x87 value to quad exactly", () => {
    expect(x87ToQuad(0x3fff_8000_0000_0000_0000n)).toBe(quadOne);
    expect(x87ToQuad(0xbfff_c000_0000_0000_0000n)).toBe((1n << 127n) | quadOne | (1n << 111n));
    expect(x87ToQuad(0x7fff_8000_0000_0000_0000n)).toBe(0x7fffn << 112n);
  });

  it("keeps x87 subnormals as quad subnormals", () => {
    expect(x87ToQuad(1n)).toBe(1n << 49n);
  });

  it("widens doubles, subnormals included", () => {
    expect(doubleToQuad(1)).toBe(quadOne);
    expect(doubleToQuad(-0)).toBe(1n << 127n);
    expect(doubleToQuad(Number.POSITIVE_INFINITY)).toBe(0x7fffn << 112n);
    expect(doubleToQuad(5e-324)).toBe(BigInt(16383 - 1074) << 112n);
  });
});

describe("bytes", () => {
  it("round trips doubles and Latin-1 text", () => {
    expect(bitsToDouble(doubleBits(0.1))).toBe(0.1);
    expect(doubleBits(1)).toBe(0x3ff0_0000_0000_0000n);
    expect([...latin1("aÿ")]).toEqual([0x61, 0xff]);
    expect(fromLatin1(Uint8Array.of(0x41, 0))).toBe("A\u0000");
  });
});
