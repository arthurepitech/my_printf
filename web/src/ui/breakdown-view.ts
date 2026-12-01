import { explainSpec } from "../core/explain";
import type { Segment } from "../core/format";
import { escapeText } from "../core/visible";
import { h } from "./dom";

const KIND_LABELS: Record<string, string> = {
  percent: "Start",
  flags: "Flags",
  width: "Width",
  precision: "Precision",
  length: "Length",
  conversion: "Conversion",
};

/** The format as colored pieces: text, then each part of each specification. */
export function formatStrip(segments: readonly Segment[]): HTMLElement {
  const strip = h("p", { class: "strip" });
  for (const segment of segments) {
    if (segment.kind === "text") {
      strip.append(h("span", { class: "seg seg--text" }, escapeText(segment.text)));
      continue;
    }
    const group = h("span", { class: "strip__spec" });
    for (const part of segment.spec.parts) group.append(h("span", { class: `seg seg--${part.kind}` }, escapeText(part.text)));
    strip.append(group);
  }
  return strip;
}

/** One card per specification: every part named and explained, then the notes. */
export function breakdownList(segments: readonly Segment[]): HTMLElement {
  const specs = segments.flatMap((segment) => (segment.kind === "spec" ? [segment.spec] : []));
  if (specs.length === 0) return h("p", { class: "breakdown__empty" }, "No % in this format: printf copies it as it is.");
  return h(
    "ol",
    { class: "breakdown" },
    ...specs.map((spec) => {
      const explanation = explainSpec(spec);
      return h(
        "li",
        { class: "spec-card" },
        h("p", { class: "spec-card__head" }, h("code", {}, escapeText(spec.text)), h("span", {}, explanation.summary)),
        h(
          "dl",
          { class: "spec-card__parts" },
          ...explanation.parts
            .filter((part) => part.kind !== "percent")
            .map((part) => h("div", { class: `spec-part spec-part--${part.kind}` }, h("dt", {}, h("span", { class: "spec-part__kind" }, KIND_LABELS[part.kind] ?? part.kind), h("code", {}, escapeText(part.text))), h("dd", {}, part.detail))),
        ),
        explanation.notes.length === 0 ? null : h("ul", { class: "spec-card__notes" }, ...explanation.notes.map((note) => h("li", {}, note))),
      );
    }),
  );
}
