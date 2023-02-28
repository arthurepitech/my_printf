import { differingRange } from "../core/compare";
import type { RunResult } from "../core/runtime";
import { visibleTokens, type Token } from "../core/visible";
import { h } from "./dom";

const SHOWN_BYTES = 1500;

function tokenNode(token: Token, highlighted: boolean): HTMLElement {
  const classes = ["byte", `byte--${token.kind}`];
  if (highlighted) classes.push("is-diff");
  if (token.label === undefined) return h("span", { class: classes.join(" ") }, token.text);
  return h("span", { class: classes.join(" "), title: token.label }, h("span", { "aria-hidden": "true" }, token.text), h("span", { class: "sr-only" }, ` ${token.label} `));
}

/** The bytes, with the [start, end) range marked as different. */
function bytesNode(bytes: Uint8Array, range: [number, number] | null): HTMLElement {
  const shown = bytes.subarray(0, Math.min(bytes.length, SHOWN_BYTES));
  const code = h("code", {});
  const [start, end] = range ?? [shown.length, shown.length];
  const parts: [Uint8Array, boolean, number][] = [
    [shown.subarray(0, Math.min(start, shown.length)), false, 0],
    [shown.subarray(Math.min(start, shown.length), Math.min(end, shown.length)), true, start],
    [shown.subarray(Math.min(end, shown.length)), false, end],
  ];
  for (const [part, highlighted] of parts) for (const token of visibleTokens(part)) code.append(tokenNode(token, highlighted));
  if (range !== null && start === end && start <= shown.length) code.append(h("span", { class: "byte byte--missing is-diff", title: "missing bytes" }, "▏"));
  if (bytes.length === 0) code.append(h("span", { class: "byte byte--empty" }, "(nothing)"));
  if (bytes.length > shown.length) code.append(h("span", { class: "byte byte--more" }, ` … ${(bytes.length - shown.length).toLocaleString("en-US")} more bytes`));
  return h("pre", { class: "result__bytes", tabindex: "0" }, code);
}

function fact(term: string, value: string, different: boolean): HTMLElement {
  return h("div", { class: different ? "is-diff" : "" }, h("dt", {}, term), h("dd", {}, value));
}

export interface ResultOptions {
  title: string;
  detail: string;
  result: RunResult;
  other: RunResult | null;
  /** my_printf's column: it never sets errno, so errno is not compared. */
  mine?: boolean;
}

/** One column: title, the bytes, and the return value, errno and %n values. */
export function resultNode({ title, detail, result, other, mine = false }: ResultOptions): HTMLElement {
  const difference = other === null ? null : differingRange(result.output, other.output);
  const range: [number, number] | null = difference === null ? null : [difference.start, difference.endA];
  const facts = h(
    "dl",
    { class: "result__facts" },
    fact("returned", String(result.returned), other !== null && other.returned !== result.returned),
    mine ? fact("errno", "not compared: the subject forbids the C library, errno included", false) : fact("errno", result.errno ?? "unchanged", false),
  );
  if (result.counts.length > 0)
    facts.append(fact("%n stored", result.counts.join(", "), other !== null && other.counts.join() !== result.counts.join()));
  return h(
    "div",
    { class: "result" },
    h("p", { class: "result__title" }, h("strong", {}, title), h("span", {}, detail)),
    bytesNode(result.output, range),
    facts,
  );
}
