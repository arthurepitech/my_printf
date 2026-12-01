import { describe, expect, it } from "vitest";
import { explainSpec } from "../../src/core/explain";
import { parseSpec } from "../../src/core/format";

const explain = (text: string) => explainSpec(parseSpec(text, 0));

describe("explainSpec", () => {
  it("names the conversion", () => {
    expect(explain("%-8.3f").summary).toBe("Fixed point");
    expect(explain("%y").summary).toBe("Unknown conversion");
    expect(explain("%-5").summary).toBe("Unfinished specification");
  });

  it("explains each part in plain words", () => {
    const parts = explain("%+08.3d").parts;
    expect(parts.find((part) => part.kind === "flags")?.detail).toContain("always write a sign");
    expect(parts.find((part) => part.kind === "width")?.detail).toBe("at least 8 characters, padded");
    expect(parts.find((part) => part.kind === "precision")?.detail).toBe("at least 3 digits, zeros added in front");
  });

  it("adapts the precision to the conversion", () => {
    expect(explain("%.2s").parts.find((part) => part.kind === "precision")?.detail).toBe("at most 2 bytes of the string");
    expect(explain("%.4g").parts.find((part) => part.kind === "precision")?.detail).toBe("4 significant digits");
  });

  it("warns about flags that cancel each other", () => {
    expect(explain("%-05d").notes).toContain("0 is ignored: - wins.");
    expect(explain("%+ d").notes).toContain("The space is ignored: + wins.");
    expect(explain("%08.3d").notes).toContain("0 is ignored for integers when a precision is given.");
    expect(explain("%05s").notes).toContain("Text is padded with spaces, never zeros.");
  });

  it("explains errors and glibc's second parser", () => {
    expect(explain("%w3d").notes.join(" ")).toContain("EINVAL");
    expect(explain("%2147483648d").parts.find((part) => part.kind === "width")?.detail).toContain("EOVERFLOW");
    expect(explain("%y").notes.join(" ")).toContain("second parser");
  });

  it("describes C23 bit widths", () => {
    expect(explain("%wf16d").parts.find((part) => part.kind === "length")?.detail).toBe("int_fast16_t (C23 bit width)");
  });
});

describe("flag details", () => {
  it("names each flag only when there are several", () => {
    expect(explain("%-d").parts.find((part) => part.kind === "flags")?.detail).toBe("left-justify: padding goes after the value");
    expect(explain("%+ d").parts.find((part) => part.kind === "flags")?.detail).toBe("+: always write a sign, + or -; space: a space where a + sign would go");
  });
});
