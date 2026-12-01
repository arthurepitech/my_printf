/**
 * What the page ships that this project did not write, with the licence texts: the WebAssembly
 * side from third-party/components.json, the npm side from package-lock.json (the packages the
 * page depends on, and the bundler's runtime helpers), so the list follows the lockfile.
 *
 *   node scripts/third-party.ts --write   writes src/generated/third-party.json and ../THIRD-PARTY.md
 *   node scripts/third-party.ts --check   fails when ../THIRD-PARTY.md is not what --write writes
 */
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

export interface Component {
  name: string;
  version: string;
  license: string;
  url: string;
  role: string;
  /** "webassembly": compiled into the module; "npm": bundled into the page. */
  origin: "webassembly" | "npm";
  text: string;
}

export interface ThirdParty {
  components: Component[];
  notShipped: string[];
}

interface Declared {
  name: string;
  version: string;
  license: string;
  url: string;
  role: string;
  licenseFile: string;
}

export interface Declarations {
  webassembly: Declared[];
  /** The page's dependencies in package.json, each with what it brings. */
  npm: Record<string, string>;
  /** Packages of the build whose runtime helpers end up in the page. */
  bundler: Record<string, string>;
  notShipped: string[];
}

export interface Lockfile {
  packages: Record<string, { version?: string; license?: string; dev?: boolean }>;
}

/** What --write needs from node_modules: a package's repository and licence file. */
export interface PackageFiles {
  repository(name: string): string;
  licenseText(name: string): string;
}

const ROOT = join(dirname(fileURLToPath(import.meta.url)), "..");
const OUTPUT = join(ROOT, "src/generated/third-party.json");
const MARKDOWN = join(ROOT, "../THIRD-PARTY.md");

/** The packages the lockfile installs for the page itself, development tools aside. */
export function productionPackages(lock: Lockfile): string[] {
  return Object.entries(lock.packages)
    .filter(([path, entry]) => path.startsWith("node_modules/") && entry.dev !== true)
    .map(([path]) => path.slice(path.lastIndexOf("node_modules/") + "node_modules/".length))
    .sort();
}

/** Vite's licence file goes on with the licences of what its Node side bundles, not shipped here. */
export function ownLicense(text: string): string {
  const bundled = text.indexOf("\n# Licenses of bundled dependencies");
  return (bundled < 0 ? text : text.slice(0, bundled)).trim();
}

/** "git+https://github.com/a/b.git" or { url } to "https://github.com/a/b". */
export function repositoryUrl(repository: unknown): string {
  const raw = typeof repository === "string" ? repository : typeof repository === "object" && repository !== null && "url" in repository ? String(repository.url) : "";
  return raw.replace(/^git\+/, "").replace(/\.git$/, "");
}

function npmComponent(lock: Lockfile, name: string, role: string, files: PackageFiles): Component {
  const entry = lock.packages[`node_modules/${name}`];
  if (entry?.version === undefined || entry.license === undefined) throw new Error(`${name} has no version or licence in package-lock.json`);
  return { name, version: entry.version, license: entry.license, url: files.repository(name), role, origin: "npm", text: ownLicense(files.licenseText(name)) };
}

export function collect(declarations: Declarations, lock: Lockfile, files: PackageFiles, licenseFile: (name: string) => string): ThirdParty {
  const undescribed = productionPackages(lock).filter((name) => declarations.npm[name] === undefined);
  if (undescribed.length > 0) throw new Error(`describe ${undescribed.join(", ")} in third-party/components.json`);
  const stale = Object.keys(declarations.npm).filter((name) => !productionPackages(lock).includes(name));
  if (stale.length > 0) throw new Error(`${stale.join(", ")} is described but no longer a dependency`);
  const webassembly = declarations.webassembly.map(({ licenseFile: file, ...component }): Component => ({ ...component, origin: "webassembly", text: licenseFile(file).trim() }));
  const npm = Object.entries({ ...declarations.npm, ...declarations.bundler }).map(([name, role]) => npmComponent(lock, name, role, files));
  return { components: [...webassembly, ...npm], notShipped: declarations.notShipped };
}

/** The names a bundle module id or asset path comes from: a package, or the bundler itself. */
export function packageOf(id: string): string | null {
  const plain = id.replace(/^\0/, "");
  const at = plain.lastIndexOf("node_modules/");
  if (at >= 0) {
    const parts = plain.slice(at + "node_modules/".length).split("/");
    return parts[0]?.startsWith("@") === true ? `${parts[0]}/${parts[1] ?? ""}` : (parts[0] ?? null);
  }
  if (plain.startsWith("vite/") || plain === "__vite-browser-external") return "vite";
  if (plain.startsWith("rolldown/")) return "rolldown";
  return null;
}

export function markdown({ components, notShipped }: ThirdParty): string {
  const row = (component: Component) => `| ${component.name} | ${component.version} | ${component.license} | ${component.url} | ${component.role} |`;
  const table = (origin: Component["origin"]) => ["| Component | Version | Licence | Upstream | What it does here |", "|---|---|---|---|---|", ...components.filter((component) => component.origin === origin).map(row)];
  return [
    "# Third-party software",
    "",
    "What the web page ships that this project did not write. The page lists the same components,",
    "with their licence texts, under \"Third-party software\" in its footer. Generated by",
    "`node web/scripts/third-party.ts --write` from `web/third-party/components.json` and",
    "`web/package-lock.json`; the CI fails when this file is out of date.",
    "",
    "## Compiled into the WebAssembly module",
    "",
    ...table("webassembly"),
    "",
    "## Bundled into the page from npm",
    "",
    ...table("npm"),
    "",
    "## Not shipped",
    "",
    ...notShipped.map((line) => `- ${line}`),
    "",
  ].join("\n");
}

function readJson<T>(path: string): T {
  return JSON.parse(readFileSync(path, "utf8")) as T;
}

const nodeModules: PackageFiles = {
  repository: (name) => repositoryUrl(readJson<{ repository?: unknown }>(join(ROOT, "node_modules", name, "package.json")).repository),
  licenseText(name) {
    const directory = join(ROOT, "node_modules", name);
    const file = readdirSync(directory).find((entry) => /^licen[cs]e/i.test(entry));
    if (file === undefined) throw new Error(`${name} has no licence file`);
    return readFileSync(join(directory, file), "utf8");
  },
};

/** The list from the files of this repository and its node_modules. */
export function generate(): ThirdParty {
  return collect(
    readJson<Declarations>(join(ROOT, "third-party/components.json")),
    readJson<Lockfile>(join(ROOT, "package-lock.json")),
    nodeModules,
    (file) => readFileSync(join(ROOT, "third-party/licenses", file), "utf8"),
  );
}

function main(mode: string | undefined): void {
  const list = generate();
  if (mode === "--write") {
    mkdirSync(dirname(OUTPUT), { recursive: true });
    writeFileSync(OUTPUT, `${JSON.stringify(list, null, 2)}\n`);
    writeFileSync(MARKDOWN, markdown(list));
    return;
  }
  if (mode === "--check") {
    const current = existsSync(MARKDOWN) ? readFileSync(MARKDOWN, "utf8") : "";
    if (current !== markdown(list)) {
      console.error("THIRD-PARTY.md is out of date: run node web/scripts/third-party.ts --write");
      process.exit(1);
    }
    return;
  }
  console.error("usage: node scripts/third-party.ts --write | --check");
  process.exit(2);
}

if (import.meta.main) main(process.argv[2]);
