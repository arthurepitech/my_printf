import { entersSecondMode, isKnown, type ParsedSpec, type PartKind } from "./format";

interface PartExplanation {
  kind: PartKind;
  text: string;
  title: string;
  detail: string;
}

export interface SpecExplanation {
  summary: string;
  parts: PartExplanation[];
  notes: string[];
}

const FLAG_MEANINGS: Record<string, string> = {
  "-": "left-justify: padding goes after the value",
  "+": "always write a sign, + or -",
  " ": "a space where a + sign would go",
  "#": "alternate form: 0x or 0b prefix, a leading 0 in octal, a decimal point that stays",
  "0": "pad with zeros instead of spaces",
  "'": "group thousands (the C locale has no grouping)",
  I: "locale digits (glibc; in the C locale, floating point digits disappear)",
};

const CONVERSION_MEANINGS: Record<string, [string, string]> = {
  d: ["Signed decimal", "an int, printed in base 10"],
  i: ["Signed decimal", "same as %d when printing"],
  u: ["Unsigned decimal", "the bits read as an unsigned number"],
  o: ["Octal", "unsigned, in base 8"],
  x: ["Hexadecimal", "unsigned, in base 16 with a to f"],
  X: ["Hexadecimal", "unsigned, in base 16 with A to F"],
  b: ["Binary", "unsigned, in base 2 (C23)"],
  B: ["Binary", "unsigned, in base 2, 0B prefix with # (C23)"],
  c: ["Character", "one byte"],
  C: ["Wide character", "same as %lc"],
  s: ["String", "the bytes up to the terminating zero"],
  S: ["Wide string", "same as %ls"],
  p: ["Pointer", "an address in hexadecimal, (nil) for a null pointer"],
  n: ["Count", "prints nothing: stores the number of bytes written so far"],
  "%": ["Percent sign", "a literal %"],
  f: ["Fixed point", "a double with 6 decimals by default"],
  F: ["Fixed point", "like %f, with INF and NAN in capitals"],
  e: ["Scientific", "one digit, decimals, then e and the power of ten"],
  E: ["Scientific", "like %e, with E"],
  g: ["Shortest", "%e or %f, whichever suits the exponent, trailing zeros removed"],
  G: ["Shortest", "like %g, with E"],
  a: ["Hexadecimal floating point", "exact: hexadecimal digits and a power of two"],
  A: ["Hexadecimal floating point", "like %a, in capitals"],
};

const LENGTH_MEANINGS: Record<string, string> = {
  hh: "char: the value is truncated to 8 bits",
  h: "short: the value is truncated to 16 bits",
  l: "long, or a wide character with c and s",
  ll: "long long, or long double for floating point",
  L: "long double (and long long for integers, in glibc)",
  q: "long long (an old BSD name)",
  j: "intmax_t",
  z: "size_t",
  Z: "size_t (an old glibc name)",
  t: "ptrdiff_t",
};

function lengthMeaning(length: string): string {
  const fixed = LENGTH_MEANINGS[length];
  if (fixed !== undefined) return fixed;
  const fast = length.startsWith("wf");
  const bits = length.slice(fast ? 2 : 1);
  return `${fast ? "int_fast" : "int"}${bits}_t (C23 bit width)`;
}

function precisionMeaning(conversion: string, value: string): string {
  if ("diuoxXbB".includes(conversion)) return `at least ${value} digits, zeros added in front`;
  if ("fFeEaA".includes(conversion)) return `${value} digits after the decimal point`;
  if ("gG".includes(conversion)) return `${value} significant digits`;
  if ("sS".includes(conversion)) return `at most ${value} bytes of the string`;
  return "no effect on this conversion";
}

function amountText(spec: ParsedSpec, kind: "width" | "precision"): string {
  const amount = kind === "width" ? spec.width : spec.precision;
  if (amount.kind === "star") return "taken from the next int argument";
  if (amount.kind === "number" && amount.overflow) return "larger than INT_MAX: the call fails with EOVERFLOW";
  return amount.kind === "number" ? String(amount.value) : "";
}

function explainPart(spec: ParsedSpec, kind: PartKind, text: string): PartExplanation {
  switch (kind) {
    case "percent":
      return { kind, text, title: "Start", detail: "a conversion specification begins" };
    case "flags": {
      const flags = [...new Set(text)];
      const meaning = (flag: string): string => FLAG_MEANINGS[flag] ?? "";
      const detail = flags.length === 1 ? meaning(flags[0] ?? "") : flags.map((flag) => `${flag === " " ? "space" : flag}: ${meaning(flag)}`).join("; ");
      return { kind, text, title: "Flags", detail };
    }
    case "width": {
      const amount = amountText(spec, "width");
      return { kind, text, title: "Width", detail: spec.width.kind === "star" ? `${amount}; a negative value means left-justified` : `at least ${amount} characters, padded` };
    }
    case "precision": {
      const amount = amountText(spec, "precision");
      return { kind, text, title: "Precision", detail: spec.precision.kind === "star" ? `${amount}; a negative value means none` : precisionMeaning(spec.conversion, amount) };
    }
    case "length":
      return { kind, text, title: "Length", detail: lengthMeaning(text) };
    case "conversion": {
      const meaning = CONVERSION_MEANINGS[text];
      return meaning === undefined
        ? { kind, text, title: "Unknown conversion", detail: "not a conversion: glibc prints the specification back" }
        : { kind, text, title: meaning[0], detail: meaning[1] };
    }
  }
}

function notes(spec: ParsedSpec): string[] {
  const list: string[] = [];
  const integer = "diuoxXbB".includes(spec.conversion);
  if (spec.flags.includes("-") && spec.flags.includes("0")) list.push("0 is ignored: - wins.");
  if (spec.flags.includes("+") && spec.flags.includes(" ")) list.push("The space is ignored: + wins.");
  if (integer && spec.flags.includes("0") && spec.precision.kind !== "none") list.push("0 is ignored for integers when a precision is given.");
  if ("uoxXbB".includes(spec.conversion) && /[+ ]/.test(spec.flags)) list.push("+ and space only apply to signed conversions.");
  if ("csSCp%".includes(spec.conversion) && spec.conversion !== "" && spec.flags.includes("0")) list.push("Text is padded with spaces, never zeros.");
  if (spec.conversion === "c" && spec.precision.kind !== "none") list.push("The precision has no effect on %c.");
  if (spec.conversion === "%" && spec.text !== "%%") list.push("Flags, width and precision mean nothing to %%.");
  if (spec.badLength) list.push("Invalid bit width: only w8, w16, w32 and w64 exist. The call fails with EINVAL.");
  if (spec.conversion === "") list.push("Unfinished: at the end of the format, the call fails with EINVAL (unless glibc's second parser is already in use).");
  else if (entersSecondMode(spec) && !spec.badLength) list.push("From here on, glibc reads the format with its second parser: a % left at the very end is printed instead of failing.");
  return list;
}

export function explainSpec(spec: ParsedSpec): SpecExplanation {
  const conversion = CONVERSION_MEANINGS[spec.conversion];
  const summary = spec.conversion === "" ? "Unfinished specification" : isKnown(spec) && conversion !== undefined ? conversion[0] : "Unknown conversion";
  return { summary, parts: spec.parts.map((part) => explainPart(spec, part.kind, part.text)), notes: notes(spec) };
}
