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

interface RecordedSnprintf {
  returned: number;
  errno: ErrorName | null;
  output: string;
  counts: number[];
}

/** What glibc did with each case, tests/golden/glibc.json (recorded in CI). */
export interface ReferenceDocument {
  library: string;
  machine: string;
  cases: Record<string, { args: { type: string; value?: string; bits?: string }[]; snprintf: RecordedSnprintf }>;
}

/**
 * What my_printf itself printed on x86-64 for the cases WebAssembly cannot
 * run, tests/golden/native.json: written by make native in CI, for one commit.
 */
export interface NativeDocument {
  commit: string;
  machine: { os: string; libc: string; arch: string; cpu: string };
  cases: Record<string, { snprintf: RecordedSnprintf }>;
}

/**
 * How far the x86-64 recording can be trusted for this build: it must exist
 * and come from the very commit the page was built from.
 */
export type RecordingStatus =
  | { kind: "current"; commit: string; machine: NativeDocument["machine"] }
  | { kind: "stale"; commit: string; build: string; machine: NativeDocument["machine"] }
  | { kind: "missing" };

export type Recording =
  | { kind: "current"; result: RunResult; commit: string }
  | { kind: "stale"; result: RunResult; commit: string; build: string }
  | { kind: "missing" };

interface NativeCase {
  /** Why WebAssembly cannot run the case, in plain words. */
  reason: string;
  recording: Recording;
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
  /** Set when the case cannot run in WebAssembly. */
  native: NativeCase | null;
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

function recorded(snprintf: RecordedSnprintf): RunResult {
  return {
    returned: snprintf.returned,
    errno: snprintf.errno,
    output: latin1(snprintf.output),
    counts: snprintf.counts.map((count) => BigInt(count)),
  };
}

export function recordingStatus(native: NativeDocument | null, buildCommit: string): RecordingStatus {
  if (native === null) return { kind: "missing" };
  if (native.commit !== buildCommit || buildCommit === "" || buildCommit.endsWith("-dirty"))
    return { kind: "stale", commit: native.commit, build: buildCommit, machine: native.machine };
  return { kind: "current", commit: native.commit, machine: native.machine };
}

function recording(key: string, native: NativeDocument | null, status: RecordingStatus): Recording {
  const entry = native?.cases[key];
  if (entry === undefined || status.kind === "missing") return { kind: "missing" };
  if (status.kind === "stale") return { kind: "stale", result: recorded(entry.snprintf), commit: status.commit, build: status.build };
  return { kind: "current", result: recorded(entry.snprintf), commit: status.commit };
}

/**
 * Joins the case table with glibc's results (every case must have one) and
 * with my_printf's x86-64 recording, for the cases marked native.
 */
export function buildLibrary(cases: CasesDocument, reference: ReferenceDocument, native: NativeDocument | null, buildCommit: string): LibraryGroup[] {
  const status = recordingStatus(native, buildCommit);
  return cases.groups.map((group) => ({
    id: group.id,
    title: group.title,
    summary: group.summary,
    cases: group.cases.map((item) => {
      const key = `${group.id}/${item.id}`;
      const glibc = reference.cases[key];
      if (glibc === undefined) throw new Error(`no glibc result for ${key}`);
      return {
        key,
        group: group.id,
        format: item.format,
        args: item.args.map(([type, text], index) => ({
          type,
          text: text ?? "NULL",
          value: argumentValue(type, text, glibc.args[index]),
        })),
        note: item.note ?? null,
        buffer: item.buffer ?? DEFAULT_BUFFER,
        native: item.native === undefined ? null : { reason: item.native, recording: recording(key, native, status) },
        reference: recorded(glibc.snprintf),
      };
    }),
  }));
}
