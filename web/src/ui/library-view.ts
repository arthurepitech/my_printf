import { compareResults } from "../core/compare";
import type { LibraryCase, LibraryGroup } from "../core/library";
import { runFormat, type PrintfModule, type RunResult } from "../core/runtime";
import { latin1 } from "../core/values";
import { escapeText } from "../core/visible";
import { badge } from "./badge";
import { h } from "./dom";
import { resultNode } from "./output-view";

type Outcome = { kind: "same" | "diff"; mine: RunResult } | { kind: "native" };

/** Runs a case in WebAssembly, unless it can only run on x86-64. */
function runCase(module: PrintfModule, item: LibraryCase): Outcome {
  if (item.native !== null) return { kind: "native" };
  const mine = runFormat(module, "mine", latin1(item.format), item.args.map((arg) => arg.value), item.buffer);
  return { kind: compareResults(mine, item.reference).identical ? "same" : "diff", mine };
}

function callText(item: LibraryCase): HTMLElement {
  const call = h("code", { class: "case__call" }, h("span", { class: "case__fn" }, "printf"), "(", h("span", { class: "case__format" }, `"${escapeText(item.format)}"`));
  for (const arg of item.args) {
    const text = arg.type === "string" || arg.type === "wstring" ? (arg.text === "NULL" ? "NULL" : `"${escapeText(arg.text)}"`) : arg.text;
    call.append(", ", h("span", { class: "case__arg" }, arg.type === "count" ? `&(${arg.text}){0}` : text));
  }
  call.append(")");
  return call;
}

function argumentChips(item: LibraryCase): HTMLElement | null {
  if (item.args.length === 0) return null;
  const chips = item.args.map((arg) => h("li", { class: "chip" }, h("span", { class: "chip__type" }, arg.type === "count" ? `${arg.text} *` : arg.type), h("span", { class: "chip__value" }, arg.type === "count" ? "for %n" : arg.text)));
  return h("ul", { class: "chips", "aria-label": "Arguments" }, ...chips);
}

function caseCard(item: LibraryCase, outcome: Outcome, reference: string): HTMLElement {
  const id = `case-${item.key.replace(/[^a-z0-9]+/gi, "-")}`;
  const results =
    outcome.kind === "native"
      ? h(
          "div",
          { class: "case__results" },
          h("div", { class: "result result--native" }, h("p", { class: "result__title" }, h("strong", {}, "my_printf"), h("span", {}, "not run here")), h("p", { class: "result__native" }, `${item.native ?? ""}. On x86-64, the golden tests compare this case with glibc on every push.`)),
          resultNode({ title: reference, detail: "recorded on x86-64", result: item.reference, other: null }),
        )
      : h(
          "div",
          { class: "case__results" },
          resultNode({ title: "my_printf", detail: "WebAssembly, this tab", result: outcome.mine, other: item.reference }),
          resultNode({ title: reference, detail: "recorded on x86-64", result: item.reference, other: outcome.mine }),
        );
  return h(
    "li",
    { class: `case case--${outcome.kind}` },
    h(
      "article",
      { "aria-labelledby": id },
      h("header", { class: "case__head" }, h("h4", { id, class: "case__title" }, callText(item)), badge(outcome.kind)),
      argumentChips(item),
      item.note === null ? null : h("p", { class: "case__note" }, item.note),
      results,
    ),
  );
}

interface GroupState {
  group: LibraryGroup;
  button: HTMLButtonElement;
  status: HTMLElement;
}

/** The case library: topics on one side, their cases and results on the other. */
export class LibraryView {
  readonly element: HTMLElement;
  private readonly states: GroupState[];
  private readonly panel: HTMLElement;
  private readonly summary: HTMLElement;

  constructor(
    private readonly module: PrintfModule,
    private readonly groups: readonly LibraryGroup[],
    private readonly reference: string,
  ) {
    this.summary = h("p", { class: "library__summary", role: "status" });
    this.panel = h("div", { class: "library__panel", id: "library-panel", tabindex: "-1" });
    this.states = groups.map((group) => {
      const status = h("span", { class: "topic__status" }, `${group.cases.length} cases`);
      const button = h("button", { class: "topic", type: "button", "aria-controls": "library-panel" }, h("span", { class: "topic__title" }, group.title), status);
      button.addEventListener("click", () => this.select(group.id, true));
      return { group, button, status };
    });
    const runAll = h("button", { class: "button button--primary", type: "button" }, "Run every case");
    runAll.addEventListener("click", () => this.runAll());
    this.element = h(
      "div",
      { class: "library__inner" },
      h("div", { class: "library__bar" }, runAll, this.summary),
      h("div", { class: "library__body" }, h("nav", { class: "topics", "aria-label": "Topics" }, h("ul", {}, ...this.states.map((state) => h("li", {}, state.button)))), this.panel),
    );
    this.summary.textContent = `${this.total()} cases in ${groups.length} topics. Pick a topic, or run them all.`;
    this.select(groups[0]?.id ?? "", false);
  }

  private total(): number {
    return this.groups.reduce((sum, group) => sum + group.cases.length, 0);
  }

  /** Shows a topic and runs its cases. */
  select(id: string, focus: boolean): void {
    const state = this.states.find((item) => item.group.id === id);
    if (state === undefined) return;
    for (const item of this.states) item.button.setAttribute("aria-pressed", String(item === state));
    const outcomes = state.group.cases.map((item) => runCase(this.module, item));
    this.markGroup(state, outcomes);
    this.panel.replaceChildren(
      h("header", { class: "library__head" }, h("h3", {}, state.group.title), h("p", {}, state.group.summary)),
      h("ol", { class: "cases" }, ...state.group.cases.map((item, index) => caseCard(item, outcomes[index] ?? { kind: "native" }, this.reference))),
    );
    if (focus) this.panel.focus({ preventScroll: false });
  }

  private markGroup(state: GroupState, outcomes: readonly Outcome[]): { same: number; diff: number; native: number } {
    const count = { same: 0, diff: 0, native: 0 };
    for (const outcome of outcomes) count[outcome.kind]++;
    const run = count.same + count.diff;
    state.status.textContent = count.diff > 0 ? `${count.diff} different` : `${count.same}/${run} identical`;
    state.button.classList.toggle("topic--diff", count.diff > 0);
    state.button.classList.toggle("topic--same", count.diff === 0);
    return count;
  }

  /** Runs the whole library and says how it went. */
  runAll(): void {
    const started = performance.now();
    const total = { same: 0, diff: 0, native: 0 };
    for (const state of this.states) {
      const count = this.markGroup(state, state.group.cases.map((item) => runCase(this.module, item)));
      total.same += count.same;
      total.diff += count.diff;
      total.native += count.native;
    }
    const run = total.same + total.diff;
    const time = Math.max(1, Math.round(performance.now() - started));
    this.summary.textContent =
      total.diff === 0
        ? `${total.same} of ${run} cases identical to glibc, run here in ${time} ms. ${total.native} more are x86-64 only, checked by the CI.`
        : `${total.diff} of ${run} cases differ from glibc. ${total.same} identical, ${total.native} x86-64 only.`;
    this.summary.classList.toggle("is-diff", total.diff > 0);
    this.summary.classList.toggle("is-same", total.diff === 0);
    const firstDifferent = this.states.find((state) => state.button.classList.contains("topic--diff"));
    if (firstDifferent !== undefined) this.select(firstDifferent.group.id, false);
  }
}
