/**
 * Argument values, in the form the WebAssembly build receives them. The C
 * types are those of wasm32: int, long, size_t and pointers are 32 bits,
 * long long and intmax_t 64, double 64, long double 128 (IEEE quad).
 */

export const INTEGER_TYPES = [
  "int",
  "char",
  "unsigned",
  "long",
  "unsigned long",
  "long long",
  "unsigned long long",
  "intmax_t",
  "uintmax_t",
  "size_t",
  "ptrdiff_t",
  "int_fast32_t",
  "wint_t",
] as const;

export type IntegerType = (typeof INTEGER_TYPES)[number];
export type CountType = "int" | "signed char" | "short" | "long" | "long long";

export type ArgValue =
  | { kind: "integer"; type: IntegerType; value: bigint }
  | { kind: "double"; bits: bigint }
  | { kind: "long double"; quad: bigint }
  | { kind: "pointer"; value: bigint }
  | { kind: "string"; bytes: Uint8Array | null; terminated: boolean }
  | { kind: "wstring"; codes: number[] | null }
  | { kind: "count"; type: CountType };

const SIXTY_FOUR_BIT = new Set<IntegerType>(["long long", "unsigned long long", "intmax_t", "uintmax_t"]);

/** Size in bytes of an integer type in wasm32. */
export function integerSize(type: IntegerType): 4 | 8 {
  return SIXTY_FOUR_BIT.has(type) ? 8 : 4;
}

/** Size in bytes of the object a %n argument points to, in wasm32. */
export function countSize(type: CountType): 1 | 2 | 4 | 8 {
  switch (type) {
    case "signed char":
      return 1;
    case "short":
      return 2;
    case "long long":
      return 8;
    default:
      return 4;
  }
}

const doubleView = new DataView(new ArrayBuffer(8));

export function doubleBits(value: number): bigint {
  doubleView.setFloat64(0, value);
  return doubleView.getBigUint64(0);
}

export function bitsToDouble(bits: bigint): number {
  doubleView.setBigUint64(0, bits);
  return doubleView.getFloat64(0);
}

const MASK_63 = (1n << 63n) - 1n;

/**
 * The 80 bit x87 long double of the glibc reference (x86-64), as a 128 bit
 * IEEE quad: same sign, same biased exponent, the 63 fraction bits moved to
 * the top of the 112. Every x87 value, subnormals included, is exact in quad.
 */
export function x87ToQuad(bits: bigint): bigint {
  const mantissa = bits & ((1n << 64n) - 1n);
  const top = bits >> 64n;
  const sign = (top >> 15n) & 1n;
  const exponent = top & 0x7fffn;
  const fraction = (mantissa & MASK_63) << 49n;
  return (sign << 127n) | (exponent << 112n) | fraction;
}

/** A double widened to quad, exactly: what (long double)value gives in C. */
export function doubleToQuad(value: number): bigint {
  const bits = doubleBits(value);
  const sign = bits >> 63n;
  const exponent = (bits >> 52n) & 0x7ffn;
  const fraction = bits & ((1n << 52n) - 1n);
  if (exponent === 0x7ffn) return (sign << 127n) | (0x7fffn << 112n) | (fraction << 60n);
  if (exponent === 0n && fraction === 0n) return sign << 127n;
  if (exponent === 0n) {
    // Subnormal double: normal in quad. Shift the fraction up to its leading bit.
    let shift = 0n;
    let normalized = fraction;
    while ((normalized & (1n << 52n)) === 0n) {
      normalized <<= 1n;
      shift += 1n;
    }
    const quadExponent = 1n - 1023n - shift + 16383n;
    return (sign << 127n) | (quadExponent << 112n) | ((normalized & ((1n << 52n) - 1n)) << 60n);
  }
  return (sign << 127n) | ((exponent - 1023n + 16383n) << 112n) | (fraction << 60n);
}

/** Bytes of a text, one per character: the format strings are Latin-1. */
export function latin1(text: string): Uint8Array {
  const bytes = new Uint8Array(text.length);
  for (let i = 0; i < text.length; i++) bytes[i] = text.charCodeAt(i) & 0xff;
  return bytes;
}

export function fromLatin1(bytes: Uint8Array): string {
  let text = "";
  for (const byte of bytes) text += String.fromCharCode(byte);
  return text;
}
