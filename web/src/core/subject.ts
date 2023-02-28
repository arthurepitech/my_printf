/**
 * Reads ci/functions.json, written by ci/check-functions.sh on the compiled
 * libraries, and decides what the page may claim: only a passing check of
 * the very commit the site was built from counts as verified.
 */

type Verdict = "authorized" | "forbidden";

export interface LibraryImports {
  name: string;
  imports: { name: string; verdict: Verdict }[];
  /** Symbols of the compiler or the C start-up code, not calls of the sources. */
  startup: string[];
}

export interface FunctionsDocument {
  commit: string;
  /** image: the reference image the check ran in, "" outside it. */
  runner: { os: string; image: string; compiler: string; arch: string };
  allowed: string[];
  libraries: LibraryImports[];
  /** Source files where va_copy appears outside comments. */
  va_copy: string[];
  makefile: Record<string, boolean>;
  compliant: boolean;
}

export type SubjectCheck =
  | { state: "missing" }
  | { state: "verified" | "failed"; document: FunctionsDocument }
  | { state: "stale"; document: FunctionsDocument; build: string };

type Json = Record<string, unknown>;

const isObject = (value: unknown): value is Json => typeof value === "object" && value !== null && !Array.isArray(value);
const isString = (value: unknown): value is string => typeof value === "string";
const isStringArray = (value: unknown): value is string[] => Array.isArray(value) && value.every(isString);

function isLibrary(value: unknown): value is LibraryImports {
  if (!isObject(value) || !isString(value.name) || !isStringArray(value.startup) || !Array.isArray(value.imports)) return false;
  return value.imports.every((entry: unknown) => isObject(entry) && isString(entry.name) && (entry.verdict === "authorized" || entry.verdict === "forbidden"));
}

/** Anything malformed reads as no recording at all. */
export function parseFunctions(raw: unknown): FunctionsDocument | null {
  if (!isObject(raw) || !isString(raw.commit) || !isObject(raw.runner) || !isStringArray(raw.allowed)) return null;
  const { os, image, compiler, arch } = raw.runner;
  if (!isString(os) || !isString(image) || !isString(compiler) || !isString(arch)) return null;
  if (!Array.isArray(raw.libraries) || raw.libraries.length === 0 || !raw.libraries.every(isLibrary)) return null;
  if (!isStringArray(raw.va_copy) || !isObject(raw.makefile) || typeof raw.compliant !== "boolean") return null;
  const makefile = Object.fromEntries(Object.entries(raw.makefile).map(([rule, works]) => [rule, works === true]));
  return { commit: raw.commit, runner: { os, image, compiler, arch }, allowed: raw.allowed, libraries: raw.libraries, va_copy: raw.va_copy, makefile, compliant: raw.compliant };
}

/** Trusts neither the compliant flag alone nor a check of another commit. */
export function subjectCheck(raw: unknown, buildCommit: string): SubjectCheck {
  const document = parseFunctions(raw);
  if (document === null) return { state: "missing" };
  const clean =
    document.compliant &&
    document.va_copy.length === 0 &&
    Object.values(document.makefile).every(Boolean) &&
    document.libraries.every((library) => library.imports.every((entry) => entry.verdict === "authorized"));
  if (!clean) return { state: "failed", document };
  if (buildCommit === "" || buildCommit.endsWith("-dirty") || buildCommit !== document.commit) return { state: "stale", document, build: buildCommit };
  return { state: "verified", document };
}

/** "1 function imported, all authorized by the subject", or how many are not. */
export function importsSummary(library: LibraryImports): string {
  const total = library.imports.length;
  const refused = library.imports.filter((entry) => entry.verdict === "forbidden").length;
  const imported = `${total} function${total === 1 ? "" : "s"} imported`;
  return refused === 0 ? `${imported}, all authorized by the subject` : `${imported}, ${refused} not authorized by the subject`;
}

/** The names of subject/allowed-functions.txt: one per line, # starts a comment. */
export function parseAllowed(text: string): string[] {
  return text
    .split("\n")
    .map((line) => line.trim())
    .filter((line) => line !== "" && !line.startsWith("#"));
}
