import type { ErrorName, RunResult } from "./runtime";
import { INTEGER_TYPES, latin1, x87ToQuad, type ArgValue, type CountType, type IntegerType } from "./values";

/** The case table, tests/golden/cases.json. */
export interface CasesDocument {
  groups: {
    id: string;
    title: string;
    summary: string;
    cases: {
      id: string;
      format: string;
      args: [string, string | null][];
      note?: string;
      buffer?: number;
      native?: string;
      huge?: boolean;
    }[];
  }[];
}

/** What glibc did with each case, tests/golden/glibc.json (recorded in CI). */
export interface ReferenceDocument {
  library: string;
  machine: string;
  cases: Record<
    string,
    {
      args: { type: string; value?: string; bits?: string }[];
      snprintf: { returned: number; errno: ErrorName | null; output: string; counts: number[] };
    }
  >;
}

interface CaseArgument {
  type: string;
  /** As written in the case table: C source text, or the string itself. */
  text: string;
  value: ArgValue;
}

export interface LibraryCase {
  key: string;
  group: string;
  format: string;
  args: CaseArgument[];
  note: string | null;
  buffer: number;
  /** Why the case cannot run in WebAssembly, or null. */
  native: string | null;
  reference: RunResult;
}

export interface LibraryGroup {
  id: string;
  title: string;
  summary: string;
  cases: LibraryCase[];
}

const DEFAULT_BUFFER = 4096;

function isIntegerType(type: string): type is IntegerType {
  return (INTEGER_TYPES as readonly string[]).includes(type);
}

function hexBytes(hex: string): Uint8Array {
  const bytes = new Uint8Array(hex.length / 2);
  for (let i = 0; i < bytes.length; i++) bytes[i] = Number.parseInt(hex.slice(2 * i, 2 * i + 2), 16);
  return bytes;
}

function argumentValue(type: string, text: string | null, recorded: { value?: string; bits?: string } | undefined): ArgValue {
  if (type === "string") return { kind: "string", bytes: text === null ? null : latin1(text), terminated: true };
  if (type === "bytes") return { kind: "string", bytes: hexBytes(text ?? ""), terminated: false };
  if (type === "wstring") return { kind: "wstring", codes: text === null ? null : [...text].map((c) => c.codePointAt(0) ?? 0) };
  if (type === "count") return { kind: "count", type: text as CountType };
  if (type === "double") return { kind: "double", bits: BigInt(`0x${recorded?.bits ?? "0"}`) };
  if (type === "long double") return { kind: "long double", quad: x87ToQuad(BigInt(`0x${recorded?.bits ?? "0"}`)) };
  if (type === "pointer") return { kind: "pointer", value: BigInt(recorded?.value ?? "0") };
  if (isIntegerType(type)) return { kind: "integer", type, value: BigInt(recorded?.value ?? "0") };
  throw new Error(`unknown argument type ${type}`);
}

/** Joins the case table with the glibc results; every case must have one. */
export function buildLibrary(cases: CasesDocument, reference: ReferenceDocument): LibraryGroup[] {
  return cases.groups.map((group) => ({
    id: group.id,
    title: group.title,
    summary: group.summary,
    cases: group.cases.map((item) => {
      const key = `${group.id}/${item.id}`;
      const recorded = reference.cases[key];
      if (recorded === undefined) throw new Error(`no glibc result for ${key}`);
      return {
        key,
        group: group.id,
        format: item.format,
        args: item.args.map(([type, text], index) => ({
          type,
          text: text ?? "NULL",
          value: argumentValue(type, text, recorded.args[index]),
        })),
        note: item.note ?? null,
        buffer: item.buffer ?? DEFAULT_BUFFER,
        native: item.native ?? null,
        reference: {
          returned: recorded.snprintf.returned,
          errno: recorded.snprintf.errno,
          output: latin1(recorded.snprintf.output),
          counts: recorded.snprintf.counts.map((count) => BigInt(count)),
        },
      };
    }),
  }));
}
