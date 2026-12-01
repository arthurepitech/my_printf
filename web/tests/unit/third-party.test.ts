import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { collect, generate, markdown, ownLicense, packageOf, productionPackages, repositoryUrl, type Declarations, type Lockfile, type PackageFiles } from "../../scripts/third-party.ts";

const lock: Lockfile = {
  packages: {
    "": {},
    "node_modules/@fontsource/jetbrains-mono": { version: "5.3.0", license: "OFL-1.1" },
    "node_modules/vite": { version: "8.4.0", license: "MIT", dev: true },
    "node_modules/vite/node_modules/esbuild": { version: "1.0.0", license: "MIT", dev: true },
  },
};

const declarations: Declarations = {
  webassembly: [{ name: "musl", version: "1.2.6", license: "MIT", url: "https://musl.libc.org", role: "vsnprintf", licenseFile: "musl.txt" }],
  npm: { "@fontsource/jetbrains-mono": "A typeface" },
  bundler: { vite: "A polyfill" },
  notShipped: ["glibc's results are data"],
};

const files: PackageFiles = {
  repository: (name) => `https://github.com/example/${name}`,
  licenseText: (name) => `${name} licence\n# Licenses of bundled dependencies\nother licences`,
};

describe("productionPackages", () => {
  it("keeps what the page depends on, development tools aside", () => {
    expect(productionPackages(lock)).toEqual(["@fontsource/jetbrains-mono"]);
  });
});

describe("collect", () => {
  it("joins the declared components with the lockfile's versions and licence texts", () => {
    const list = collect(declarations, lock, files, (file) => `text of ${file}\n`);
    expect(list.components.map((component) => [component.name, component.version, component.license, component.origin])).toEqual([
      ["musl", "1.2.6", "MIT", "webassembly"],
      ["@fontsource/jetbrains-mono", "5.3.0", "OFL-1.1", "npm"],
      ["vite", "8.4.0", "MIT", "npm"],
    ]);
    expect(list.components[0]?.text).toBe("text of musl.txt");
    expect(list.components[2]?.text).toBe("vite licence");
  });

  it("refuses a dependency nobody described, and a description of a removed one", () => {
    expect(() => collect({ ...declarations, npm: {} }, lock, files, () => "")).toThrow("describe @fontsource/jetbrains-mono");
    expect(() => collect({ ...declarations, npm: { ...declarations.npm, gone: "x" } }, lock, files, () => "")).toThrow("gone is described");
  });
});

describe("helpers", () => {
  it("keeps a licence file up to the licences of what the package bundles itself", () => {
    expect(ownLicense("MIT\n\n# Licenses of bundled dependencies\nISC")).toBe("MIT");
    expect(ownLicense("  OFL  \n")).toBe("OFL");
  });

  it("reads a repository field as a plain address", () => {
    expect(repositoryUrl({ type: "git", url: "git+https://github.com/vitejs/vite.git" })).toBe("https://github.com/vitejs/vite");
    expect(repositoryUrl("https://github.com/a/b")).toBe("https://github.com/a/b");
    expect(repositoryUrl(undefined)).toBe("");
  });

  it("names the package a bundle module comes from", () => {
    expect(packageOf("/x/web/node_modules/@fontsource-variable/inter/index.css")).toBe("@fontsource-variable/inter");
    expect(packageOf("node_modules/@fontsource/jetbrains-mono/files/a.woff2")).toBe("@fontsource/jetbrains-mono");
    expect(packageOf("/x/node_modules/a/node_modules/b/index.js")).toBe("b");
    expect(packageOf("\0vite/modulepreload-polyfill.js")).toBe("vite");
    expect(packageOf("__vite-browser-external")).toBe("vite");
    expect(packageOf("\0rolldown/runtime.js")).toBe("rolldown");
    expect(packageOf("/x/web/src/main.ts")).toBeNull();
  });
});

describe("THIRD-PARTY.md", () => {
  it("is what the generator writes from the lockfile and node_modules", () => {
    expect(readFileSync(new URL("../../../THIRD-PARTY.md", import.meta.url), "utf8")).toBe(markdown(generate()));
  });
});
