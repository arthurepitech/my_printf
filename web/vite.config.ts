import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";
import type { Plugin } from "vite";
import { defineConfig } from "vitest/config";
import { packageOf, type ThirdParty } from "./scripts/third-party.ts";

/** The commit being built: CI's, or the working copy's, marked -dirty when it has changes. */
function buildCommit(): string {
  if (process.env.GITHUB_SHA !== undefined) return process.env.GITHUB_SHA;
  try {
    return execFileSync("git", ["describe", "--always", "--dirty", "--abbrev=40"], { encoding: "utf8" }).trim();
  } catch (error) {
    console.warn(`no git commit for this build: ${error instanceof Error ? error.message : String(error)}`);
    return "";
  }
}

/**
 * Fails the build when the bundle holds an npm package the third-party list leaves out, or
 * when the list names one the bundle no longer holds: the footer page cannot drift.
 */
function thirdPartyGuard(): Plugin {
  return {
    name: "third-party-guard",
    apply: "build",
    generateBundle(_options, bundle) {
      const list = JSON.parse(readFileSync(new URL("./src/generated/third-party.json", import.meta.url), "utf8")) as ThirdParty;
      const listed = new Set(list.components.filter((component) => component.origin === "npm").map((component) => component.name));
      const found = new Set<string>();
      for (const output of Object.values(bundle)) {
        const sources = output.type === "chunk" ? Object.keys(output.modules) : output.originalFileNames;
        for (const source of sources) {
          const name = packageOf(source);
          if (name !== null) found.add(name);
        }
      }
      const missing = [...found].filter((name) => !listed.has(name));
      const gone = [...listed].filter((name) => !found.has(name));
      if (missing.length > 0) this.error(`the page bundles ${missing.join(", ")}: describe it in third-party/components.json`);
      if (gone.length > 0) this.error(`the third-party list names ${gone.join(", ")}, which the page no longer bundles`);
    },
  };
}

export default defineConfig({
  base: "./",
  define: { __BUILD_COMMIT__: JSON.stringify(buildCommit()) },
  plugins: [thirdPartyGuard()],
  // The case table and the recordings live in tests/golden, outside web/.
  server: { fs: { allow: [".."] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
    rollupOptions: { input: { main: "index.html", thirdParty: "third-party.html" } },
  },
  test: {
    include: ["tests/unit/**/*.test.ts", "tests/integration/**/*.test.ts"],
    environment: "node",
  },
});
