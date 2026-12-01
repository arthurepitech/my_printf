import type { ArgumentSlot, SlotType } from "./format";
import { doubleBits, doubleToQuad, integerSize, latin1, type ArgValue, type IntegerType } from "./values";
import { unescapeText } from "./visible";

/** What a visitor typed for one argument: text, or a null pointer. */
export interface ArgumentInput {
  text: string;
  isNull: boolean;
}

export type Parsed = { ok: true; value: ArgValue } | { ok: false; error: string };

/** Plain names for the argument types, as shown next to each input. */
export function typeLabel(type: SlotType): string {
  if (type === "string") return "char *";
  if (type === "wstring") return "wchar_t *";
  if (type === "pointer") return "void *";
  if (type === "count") return "int * (for %n)";
  return type;
}

export function defaultText(slot: ArgumentSlot): string {
  if (slot.role !== "value") return "8";
  switch (slot.type) {
    case "double":
    case "long double":
      return "3.14159";
    case "string":
      return "hello";
    case "wstring":
      return "wide";
    case "char":
    case "wint_t":
      return "A";
    case "pointer":
      return "0x1234";
    case "count":
      return "";
    default:
      return slot.type === "unsigned" || slot.type.startsWith("u") ? "255" : "-42";
  }
}

function parseInteger(text: string, type: IntegerType): Parsed {
  const trimmed = text.trim();
  const character = /^'(.)'$/u.exec(trimmed);
  let value: bigint;
  try {
    value = character?.[1] !== undefined ? BigInt(character[1].codePointAt(0) ?? 0) : trimmed.startsWith("-") ? -BigInt(trimmed.slice(1)) : BigInt(trimmed);
  } catch {
    return { ok: false, error: "Not an integer: use digits, 0x for hexadecimal, or a character in quotes." };
  }
  const bits = BigInt(integerSize(type) * 8);
  // Like C, a negative value passed for an unsigned type wraps around.
  const low = -(1n << (bits - 1n));
  const high = (1n << bits) - 1n;
  if (value < low || value > high) return { ok: false, error: `Does not fit in a ${type} here (${bits} bits).` };
  return { ok: true, value: { kind: "integer", type, value } };
}

function parseCharacter(text: string, type: "char" | "wint_t"): Parsed {
  if (/^-?(0x[0-9a-f]+|\d+)$/i.test(text.trim())) return parseInteger(text, type === "char" ? "int" : "wint_t");
  const chars = [...unescapeText(text)];
  if (chars.length !== 1) return { ok: false, error: "One character, or its code as a number." };
  const code = chars[0]?.codePointAt(0) ?? 0;
  if (type === "char" && code > 0xff) return { ok: false, error: "A char holds one byte: use %lc for this character." };
  return { ok: true, value: { kind: "integer", type: type === "char" ? "int" : "wint_t", value: BigInt(code) } };
}

function parseFloating(text: string, type: "double" | "long double"): Parsed {
  const trimmed = text.trim().toLowerCase();
  const special: Record<string, number> = { inf: Infinity, "+inf": Infinity, infinity: Infinity, "-inf": -Infinity, "-infinity": -Infinity, nan: Number.NaN };
  let number = special[trimmed] ?? Number(trimmed);
  if (trimmed === "-nan") number = -Number.NaN;
  if (trimmed === "" || (Number.isNaN(number) && !trimmed.endsWith("nan"))) return { ok: false, error: "Not a number: try 1.5, -2e-10, inf or nan." };
  let bits = doubleBits(number);
  if (trimmed === "-nan") bits |= 1n << 63n;
  if (type === "double") return { ok: true, value: { kind: "double", bits } };
  return { ok: true, value: { kind: "long double", quad: trimmed === "-nan" ? doubleToQuad(Number.NaN) | (1n << 127n) : doubleToQuad(number) } };
}

function parseText(input: ArgumentInput, wide: boolean): Parsed {
  if (input.isNull) return { ok: true, value: wide ? { kind: "wstring", codes: null } : { kind: "string", bytes: null, terminated: true } };
  const text = unescapeText(input.text);
  if (wide) return { ok: true, value: { kind: "wstring", codes: [...text].map((c) => c.codePointAt(0) ?? 0) } };
  if ([...text].some((c) => (c.codePointAt(0) ?? 0) > 0xff)) return { ok: false, error: "char * holds bytes: use %ls for characters outside Latin-1." };
  return { ok: true, value: { kind: "string", bytes: latin1(text), terminated: true } };
}

function parsePointer(input: ArgumentInput): Parsed {
  if (input.isNull || input.text.trim().toUpperCase() === "NULL") return { ok: true, value: { kind: "pointer", value: 0n } };
  const parsed = parseInteger(input.text, "unsigned long");
  if (!parsed.ok) return { ok: false, error: "An address: hexadecimal such as 0x1234, or NULL." };
  return parsed.value.kind === "integer" ? { ok: true, value: { kind: "pointer", value: parsed.value.value } } : parsed;
}

/** Turns what was typed into the value passed to printf, or says why it cannot. */
export function parseArgument(slot: ArgumentSlot, input: ArgumentInput): Parsed {
  switch (slot.type) {
    case "double":
    case "long double":
      return parseFloating(input.text, slot.type);
    case "string":
      return parseText(input, false);
    case "wstring":
      return parseText(input, true);
    case "pointer":
      return parsePointer(input);
    case "count":
      return { ok: true, value: { kind: "count", type: slot.countType ?? "int" } };
    case "char":
    case "wint_t":
      return parseCharacter(input.text, slot.type);
    default:
      return parseInteger(input.text, slot.type);
  }
}
