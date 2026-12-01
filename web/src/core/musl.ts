import { isKnown, type ArgumentSlot, type ParsedSpec, type Segment } from "./format";
import type { ArgValue } from "./values";

/**
 * Where the reference computed in this page (Emscripten's C library, which
 * is musl) is known to print something else than glibc. The case library
 * uses glibc's own results instead, recorded on Linux.
 */
export interface MuslNote {
  spec: string;
  text: string;
}

function isNullPointer(value: ArgValue | undefined): boolean {
  if (value === undefined) return false;
  if (value.kind === "pointer") return value.value === 0n;
  if (value.kind === "string") return value.bytes === null;
  if (value.kind === "wstring") return value.codes === null;
  return false;
}

function isNaN(value: ArgValue | undefined): boolean {
  if (value?.kind !== "double") return false;
  return ((value.bits >> 52n) & 0x7ffn) === 0x7ffn && (value.bits & ((1n << 52n) - 1n)) !== 0n;
}

function isSubnormal(value: ArgValue | undefined): boolean {
  if (value?.kind !== "double") return false;
  const exponent = (value.bits >> 52n) & 0x7ffn;
  const fraction = value.bits & ((1n << 52n) - 1n);
  return exponent === 0n && fraction !== 0n;
}

function specNotes(spec: ParsedSpec, value: ArgValue | undefined): string[] {
  const c = spec.conversion;
  const notes: string[] = [];
  if (!isKnown(spec) || spec.conversion === "") notes.push("musl refuses unknown or unfinished specifications (EINVAL); glibc prints them back.");
  if ("bB".includes(c) && c !== "") notes.push("musl has no %b or %B (C23 binary): it fails with EINVAL.");
  if (spec.length.startsWith("w")) notes.push("musl has no C23 wN length modifiers: it fails with EINVAL.");
  if (["L", "q", "Z"].includes(spec.length) && "diuoxXn".includes(c)) notes.push(`glibc reads ${spec.length} as an integer length; musl does not.`);
  if (spec.length === "h" && "cCsSpfFeEgGaA".includes(c)) notes.push("musl refuses h before this conversion.");
  if (spec.flags.includes("I")) notes.push("The I flag is a glibc extension.");
  if (c === "p" && isNullPointer(value)) notes.push("A null pointer: glibc prints (nil), musl prints 0.");
  if ((c === "s" || c === "S") && isNullPointer(value)) notes.push("A null string: glibc prints (null) (or nothing below precision 6); musl reads address 0.");
  if ("aA".includes(c) && c !== "" && isSubnormal(value)) notes.push("A subnormal number: glibc writes 0x0.…p-1022, musl normalizes it (0x1.…p-10xx).");
  if ("aA".includes(c) && c !== "" && value?.kind === "long double") notes.push("long double is 128 bit here; on x86-64 glibc's %La shows the 80 bit layout (0x8p-3 for 1).");
  if ("fFeEgGaA".includes(c) && c !== "" && isNaN(value)) notes.push("NaN: both libraries print nan or -nan from the sign bit. In C, 0.0 / 0.0 computed on x86-64 has its sign bit set, so glibc shows -nan there.");
  if ("gG".includes(c) && c !== "" && spec.flags.includes("#")) notes.push("glibc has a quirk with %#g when rounding adds a digit (999999.5 gives 1.e+06); musl follows the C standard.");
  return notes;
}

export function muslNotes(segments: readonly Segment[], slots: readonly ArgumentSlot[], values: readonly ArgValue[]): MuslNote[] {
  const notes: MuslNote[] = [];
  for (const segment of segments) {
    if (segment.kind !== "spec") continue;
    const index = slots.findIndex((slot) => slot.spec === segment.spec && slot.role === "value");
    for (const text of specNotes(segment.spec, index >= 0 ? values[index] : undefined)) notes.push({ spec: segment.spec.text, text });
  }
  return notes;
}
