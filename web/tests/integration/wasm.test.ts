import { readFileSync } from "node:fs";
import { beforeAll, describe, expect, it } from "vitest";
import casesDocument from "../../../tests/golden/cases.json";
import referenceDocument from "../../../tests/golden/glibc.json";
import { compareResults } from "../../src/core/compare";
import { argumentSlots, parseFormat } from "../../src/core/format";
import { defaultText, parseArgument } from "../../src/core/inputs";
import { buildLibrary, type CasesDocument, type ReferenceDocument } from "../../src/core/library";
import { runFormat, type PrintfFactory, type PrintfModule } from "../../src/core/runtime";
import { fromLatin1, latin1 } from "../../src/core/values";

/**
 * The WebAssembly build must print exactly what glibc printed on x86-64 for
 * every case that does not depend on the size of long or pointers.
 */
const groups = buildLibrary(casesDocument as unknown as CasesDocument, referenceDocument as unknown as ReferenceDocument, null, "");
const cases = groups.flatMap((group) => group.cases);
let module: PrintfModule;

beforeAll(async () => {
  const factory = (await import("../../src/wasm/my_printf.mjs")).default as PrintfFactory;
  module = await factory({ wasmBinary: readFileSync(new URL("../../src/wasm/my_printf.wasm", import.meta.url)) });
});

describe("my_printf in WebAssembly against glibc 2.41", () => {
  it("covers the whole library", () => {
    const keys = new Set(cases.map((item) => item.key));
    expect(keys.size).toBe(Object.keys(referenceDocument.cases).length);
    expect(cases.filter((item) => item.native !== null).length).toBeLessThan(cases.length / 20);
  });

  it.each(cases.filter((item) => item.native === null).map((item) => [item.key, item] as const))("%s", (_, item) => {
    const mine = runFormat(module, "mine", latin1(item.format), item.args.map((arg) => arg.value), item.buffer);
    expect(fromLatin1(mine.output)).toBe(fromLatin1(item.reference.output));
    expect(compareResults(mine, item.reference)).toMatchObject({ identical: true });
  });
});

function run(format: string, texts: string[]) {
  const slots = argumentSlots(parseFormat(format));
  const values = slots.map((slot, index) => {
    const parsed = parseArgument(slot, { text: texts[index] ?? defaultText(slot), isNull: texts[index] === "NULL" });
    if (!parsed.ok) throw new Error(parsed.error);
    return parsed.value;
  });
  return {
    mine: runFormat(module, "mine", latin1(format), values, 256),
    reference: runFormat(module, "reference", latin1(format), values, 256),
  };
}

describe("the free mode", () => {
  it("passes typed arguments the way a variadic call does", () => {
    const { mine } = run("%d|%lld|%f|%Lf|%s|%c|%p|%n", ["-1", "-9223372036854775808", "0.5", "2.5", "str", "z", "0x10"]);
    expect(fromLatin1(mine.output)).toBe("-1|-9223372036854775808|0.500000|2.500000|str|z|0x10|");
    expect(mine.counts).toEqual([53n]);
  });

  it("agrees with musl where both follow the standard", () => {
    for (const [format, values] of [
      ["[%-8.3f|%+d|%#x]", ["3.14159", "42", "255"]],
      ["%.0f %.0f %.0f", ["0.5", "1.5", "2.5"]],
      ["%e|%g|%.20f", ["0.1", "0.0001", "0.1"]],
      ["%*d|%-*d|%.*s", ["6", "42", "-6", "42", "2", "abc"]],
    ] as const) {
      const { mine, reference } = run(format, [...values]);
      expect(compareResults(mine, reference).identical).toBe(true);
    }
  });

  it("shows where musl is not glibc", () => {
    const { mine, reference } = run("%p", ["NULL"]);
    expect(fromLatin1(mine.output)).toBe("(nil)");
    expect(fromLatin1(reference.output)).not.toBe("(nil)");
  });
});
