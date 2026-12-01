import { parseFormat } from "../core/format";
import type { LibraryCase, LibraryGroup, RecordingStatus } from "../core/library";
import { usesBonus } from "../core/musl";
import { caseOutcome, recordingText, shortCommit, summaryText, tally, type Outcome } from "../core/outcome";
import { runFormat, type PrintfModule } from "../core/runtime";
import { latin1 } from "../core/values";
import { escapeText } from "../core/visible";
import { badge } from "./badge";
import { h } from "./dom";
import { resultNode } from "./output-view";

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

/** The my_printf column: live, recorded on x86-64, or why it is not verified. */
function mineNode(item: LibraryCase, outcome: Outcome): HTMLElement {
  if (outcome.kind !== "unverified") {
    const detail = outcome.source === "live" ? "WebAssembly, this tab" : `recorded on x86-64 for this commit (${shortCommit(outcome.commit)})`;
    return resultNode({ title: "my_printf", detail, result: outcome.mine, other: item.reference, mine: true });
  }
  const { recording } = outcome;
  if (recording.kind === "stale")
    return resultNode({ title: "my_printf", detail: `recorded on x86-64 for commit ${shortCommit(recording.commit)}, not this build`, result: recording.result, other: null, mine: true });
  return h(
    "div",
    { class: "result result--missing" },
    h("p", { class: "result__title" }, h("strong", {}, "my_printf"), h("span", {}, "no x86-64 recording")),
    h("p", { class: "result__native" }, "This build has no x86-64 recording of my_printf, so this case is not verified here."),
  );
}

function liveNote(item: LibraryCase, outcome: Outcome): HTMLElement | null {
  if (item.native === null) return null;
  const stale = outcome.kind === "unverified" && outcome.recording.kind === "stale";
  return h(
    "p",
    { class: "case__live-note" },
    `Not run live in this tab: ${item.native.reason}.`,
    stale ? " Its x86-64 recording comes from another commit, so it says nothing about this build." : "",
  );
}

function caseCard(item: LibraryCase, outcome: Outcome, reference: string): HTMLElement {
  const id = `case-${item.key.replace(/[^a-z0-9]+/gi, "-")}`;
  const recorded = outcome.kind !== "unverified" && outcome.source === "recorded";
  const mine = outcome.kind === "unverified" ? null : outcome.mine;
  const bonus = usesBonus(parseFormat(item.format))
    ? h("span", { class: "tag tag--bonus", title: "A bonus of the subject, built from bonus/, with glibc's meaning" }, "bonus")
    : null;
  return h(
    "li",
    { class: `case case--${outcome.kind}` },
    h(
      "article",
      { "aria-labelledby": id },
      h(
        "header",
        { class: "case__head" },
        h("h4", { id, class: "case__title" }, callText(item)),
        h("span", { class: "case__badges" }, bonus, recorded ? h("span", { class: "tag" }, "x86-64 recording") : null, badge(outcome.kind)),
      ),
      argumentChips(item),
      item.note === null ? null : h("p", { class: "case__note" }, item.note),
      liveNote(item, outcome),
      h(
        "div",
        { class: "case__results" },
        mineNode(item, outcome),
        resultNode({ title: reference, detail: "recorded on x86-64", result: item.reference, other: mine }),
      ),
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
    private readonly recording: RecordingStatus,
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
    const nativeCount = groups.reduce((sum, group) => sum + group.cases.filter((item) => item.native !== null).length, 0);
    this.element = h(
      "div",
      { class: "library__inner" },
      h("div", { class: "library__bar" }, runAll, this.summary),
      h("p", { class: `library__recording library__recording--${recording.kind}` }, recordingText(recording, nativeCount)),
      h("div", { class: "library__body" }, h("nav", { class: "topics", "aria-label": "Topics" }, h("ul", {}, ...this.states.map((state) => h("li", {}, state.button)))), this.panel),
    );
    this.summary.textContent = `${this.total()} cases in ${groups.length} topics. Pick a topic, or run them all.`;
    this.select(groups[0]?.id ?? "", false);
  }

  private total(): number {
    return this.groups.reduce((sum, group) => sum + group.cases.length, 0);
  }

  private outcomes(group: LibraryGroup): Outcome[] {
    const runLive = (item: LibraryCase) => runFormat(this.module, "mine", latin1(item.format), item.args.map((arg) => arg.value), item.buffer);
    return group.cases.map((item) => caseOutcome(item, runLive));
  }

  /** Shows a topic and runs its cases. */
  select(id: string, focus: boolean): void {
    const state = this.states.find((item) => item.group.id === id);
    if (state === undefined) return;
    for (const item of this.states) item.button.setAttribute("aria-pressed", String(item === state));
    const outcomes = this.outcomes(state.group);
    this.markGroup(state, outcomes);
    this.panel.replaceChildren(
      h("header", { class: "library__head" }, h("h3", {}, state.group.title), h("p", {}, state.group.summary)),
      h("ol", { class: "cases" }, ...state.group.cases.map((item, index) => {
        const outcome = outcomes[index];
        return outcome === undefined ? null : caseCard(item, outcome, this.reference);
      })),
    );
    if (focus) this.panel.focus({ preventScroll: false });
  }

  private markGroup(state: GroupState, outcomes: readonly Outcome[]): Outcome[] {
    const count = tally(outcomes);
    const differ = count.live.diff + count.recorded.diff;
    const verified = count.live.same + count.recorded.same + differ;
    const pending = count.unverified > 0 ? `, ${count.unverified} not verified` : "";
    state.status.textContent = differ > 0 ? `${differ} different${pending}` : `${verified}/${verified} identical${pending}`;
    state.button.classList.toggle("topic--diff", differ > 0);
    state.button.classList.toggle("topic--same", differ === 0);
    return [...outcomes];
  }

  /** Runs the whole library and says how it went. */
  runAll(): void {
    const started = performance.now();
    const all = this.states.flatMap((state) => this.markGroup(state, this.outcomes(state.group)));
    const count = tally(all);
    const time = Math.max(1, Math.round(performance.now() - started));
    this.summary.textContent = summaryText(count, this.recording, time);
    const differ = count.live.diff + count.recorded.diff > 0;
    this.summary.classList.toggle("is-diff", differ);
    this.summary.classList.toggle("is-same", !differ && count.unverified === 0);
    this.summary.classList.toggle("is-unverified", !differ && count.unverified > 0);
    const firstDifferent = this.states.find((state) => state.button.classList.contains("topic--diff"));
    if (firstDifferent !== undefined) this.select(firstDifferent.group.id, false);
  }
}
