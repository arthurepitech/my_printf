import { defineConfig } from "vitest/config";

export default defineConfig({
  base: "./",
  // The case table and glibc's results live in tests/golden, outside web/.
  server: { fs: { allow: [".."] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
  },
  test: {
    include: ["tests/unit/**/*.test.ts", "tests/integration/**/*.test.ts"],
    environment: "node",
  },
});
