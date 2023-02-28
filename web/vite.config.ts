import { execFileSync } from "node:child_process";
import { fileURLToPath } from "node:url";
import { defineConfig } from "vitest/config";
import { thirdParty } from "./scripts/third-party.ts";

const root = fileURLToPath(new URL(".", import.meta.url));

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

export default defineConfig({
  base: "./",
  define: { __BUILD_COMMIT__: JSON.stringify(buildCommit()) },
  // The case table and the recordings live in tests/golden, outside web/.
  server: { fs: { allow: [".."] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
    rolldownOptions: { input: { index: "index.html", "third-party": "third-party.html" } },
  },
  plugins: [thirdParty(root, fileURLToPath(new URL("../THIRD-PARTY.md", import.meta.url)))],
  test: {
    include: ["tests/unit/**/*.test.ts", "tests/integration/**/*.test.ts"],
    environment: "node",
  },
});
