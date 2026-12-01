import type { CountType, IntegerType } from "./values";

/**
 * The format grammar of glibc's printf, as my_printf implements it:
 * %[flags][width][.precision][length]conversion, with one length modifier.
 */

export type PartKind = "percent" | "flags" | "width" | "precision" | "length" | "conversion";

interface SpecPart {
  kind: PartKind;
  text: string;
  start: number;
}

type Amount = { kind: "none" } | { kind: "star" } | { kind: "number"; value: number; overflow: boolean };

export interface ParsedSpec {
  start: number;
  end: number;
  text: string;
  flags: string;
  width: Amount;
  precision: Amount;
  length: string;
  conversion: string;
  parts: SpecPart[];
  /** An invalid C23 bit width, such as w3. */
  badLength: boolean;
}

export type Segment = { kind: "text"; text: string; start: number } | { kind: "spec"; spec: ParsedSpec };

const FLAG_CHARS = "-+ #0'I";
const CONVERSIONS = "diuoxXbBcCsSpn%fFeEgGaA";
const LENGTHS = ["hh", "h", "ll", "l", "L", "q", "j", "z", "Z", "t"];
const BIT_WIDTHS = ["8", "16", "32", "64"];
const INT_MAX = 2147483647;

function readNumber(format: string, at: number): { end: number; value: number; overflow: boolean } {
  let end = at;
  let value = 0;
  let overflow = false;
  while (end < format.length && /[0-9]/.test(format.charAt(end))) {
    const digit = format.charCodeAt(end) - 48;
    if (value > (INT_MAX - digit) / 10) overflow = true;
    else value = value * 10 + digit;
    end++;
  }
  return { end, value, overflow };
}

function readLength(format: string, at: number): { end: number; text: string; bad: boolean } {
  if (format.charAt(at) === "w") {
    let end = at + 1;
    if (format.charAt(end) === "f") end++;
    const digits = readNumber(format, end);
    const bits = digits.end > end ? String(digits.value) : "";
    return { end: digits.end, text: format.slice(at, digits.end), bad: digits.overflow || !BIT_WIDTHS.includes(bits) };
  }
  const name = LENGTHS.find((length) => format.startsWith(length, at));
  return { end: at + (name?.length ?? 0), text: name ?? "", bad: false };
}

function readAmount(format: string, at: number, parts: SpecPart[], kind: "width" | "precision"): { end: number; amount: Amount } {
  const prefix = kind === "precision" ? 1 : 0;
  if (format.charAt(at + prefix) === "*") {
    parts.push({ kind, text: format.slice(at, at + prefix + 1), start: at });
    return { end: at + prefix + 1, amount: { kind: "star" } };
  }
  const number = readNumber(format, at + prefix);
  if (number.end === at + prefix && prefix === 0) return { end: at, amount: { kind: "none" } };
  parts.push({ kind, text: format.slice(at, number.end), start: at });
  return { end: number.end, amount: { kind: "number", value: number.value, overflow: number.overflow } };
}

/** Parses the specification starting at the '%' found at start. */
export function parseSpec(format: string, start: number): ParsedSpec {
  const parts: SpecPart[] = [{ kind: "percent", text: "%", start }];
  let at = start + 1;
  while (at < format.length && FLAG_CHARS.includes(format.charAt(at))) at++;
  const flags = format.slice(start + 1, at);
  if (flags !== "") parts.push({ kind: "flags", text: flags, start: start + 1 });
  const width = readAmount(format, at, parts, "width");
  at = width.end;
  let precision: Amount = { kind: "none" };
  if (format.charAt(at) === ".") {
    const read = readAmount(format, at, parts, "precision");
    at = read.end;
    precision = read.amount;
    if (precision.kind === "none") precision = { kind: "number", value: 0, overflow: false };
  }
  const length = readLength(format, at);
  if (length.text !== "") parts.push({ kind: "length", text: length.text, start: at });
  at = length.end;
  const conversion = format.charAt(at);
  if (conversion !== "") parts.push({ kind: "conversion", text: conversion, start: at });
  const end = conversion === "" ? at : at + 1;
  return { start, end, text: format.slice(start, end), flags, width: width.amount, precision, length: length.text, conversion, parts, badLength: length.bad };
}

export function parseFormat(format: string): Segment[] {
  const segments: Segment[] = [];
  let at = 0;
  while (at < format.length) {
    const percent = format.indexOf("%", at);
    const textEnd = percent === -1 ? format.length : percent;
    if (textEnd > at) segments.push({ kind: "text", text: format.slice(at, textEnd), start: at });
    if (percent === -1) break;
    const spec = parseSpec(format, percent);
    segments.push({ kind: "spec", spec });
    at = spec.end;
  }
  return segments;
}

export function isKnown(spec: ParsedSpec): boolean {
  return spec.conversion !== "" && CONVERSIONS.includes(spec.conversion);
}

/** glibc hands these to its second parser: unknown conversions, and h before a non integer. */
export function entersSecondMode(spec: ParsedSpec): boolean {
  return !isKnown(spec) || (spec.length === "h" && "cCsSpfFeEgGaA".includes(spec.conversion));
}

export type SlotType = IntegerType | "double" | "long double" | "pointer" | "string" | "wstring" | "count";

export interface ArgumentSlot {
  spec: ParsedSpec;
  role: "width" | "precision" | "value";
  type: SlotType;
  countType?: CountType;
}

/** Sizes in wasm32, where the playground runs: long and size_t are 32 bits. */
const WIDE_LENGTHS = new Set(["l", "ll", "L", "q", "j", "w64", "wf64"]);
const LONG_DOUBLE_LENGTHS = new Set(["ll", "L", "q", "j", "w64", "wf64"]);

function integerType(length: string, signed: boolean): IntegerType {
  if (length === "l") return signed ? "long" : "unsigned long";
  if (["ll", "L", "q", "w64", "wf64"].includes(length)) return signed ? "long long" : "unsigned long long";
  if (length === "j") return signed ? "intmax_t" : "uintmax_t";
  if (length === "z" || length === "Z") return "size_t";
  if (length === "t") return "ptrdiff_t";
  return signed ? "int" : "unsigned";
}

function countType(length: string): CountType {
  if (["hh", "w8", "wf8"].includes(length)) return "signed char";
  if (["h", "w16", "wf16"].includes(length)) return "short";
  if (["ll", "L", "q", "j", "w64", "wf64"].includes(length)) return "long long";
  if (["l", "z", "Z", "t"].includes(length)) return "long";
  return "int";
}

function valueSlot(spec: ParsedSpec): Omit<ArgumentSlot, "spec" | "role"> | null {
  const { conversion: c, length } = spec;
  if (spec.badLength || !isKnown(spec) || c === "%") return null;
  if ("di".includes(c)) return { type: integerType(length, true) };
  if ("uoxXbB".includes(c)) return { type: integerType(length, false) };
  if (c === "c" || c === "C") return { type: c === "C" || WIDE_LENGTHS.has(length) ? "wint_t" : "char" };
  if (c === "s" || c === "S") return { type: c === "S" || WIDE_LENGTHS.has(length) ? "wstring" : "string" };
  if (c === "p") return { type: "pointer" };
  if (c === "n") return { type: "count", countType: countType(length) };
  return { type: LONG_DOUBLE_LENGTHS.has(length) ? "long double" : "double" };
}

/** The arguments a format reads, in order: '*' widths and precisions, then values. */
export function argumentSlots(segments: readonly Segment[]): ArgumentSlot[] {
  const slots: ArgumentSlot[] = [];
  for (const segment of segments) {
    if (segment.kind !== "spec") continue;
    const { spec } = segment;
    if (spec.width.kind === "star") slots.push({ spec, role: "width", type: "int" });
    if (spec.precision.kind === "star") slots.push({ spec, role: "precision", type: "int" });
    const value = valueSlot(spec);
    if (value !== null) slots.push({ spec, role: "value", ...value });
  }
  return slots;
}
