import { compareResults } from "../core/compare";
import { argumentSlots, parseFormat, type ArgumentSlot } from "../core/format";
import { defaultText, parseArgument, typeLabel, type ArgumentInput } from "../core/inputs";
import { muslNotes, referenceVerdict, usesBonus, type ReferenceVerdict } from "../core/musl";
import { runFormat, type PrintfModule } from "../core/runtime";
import type { ArgValue } from "../core/values";
import { latin1 } from "../core/values";
import { escapeText, unescapeText } from "../core/visible";
import { badge, type BadgeKind } from "./badge";
import { breakdownList, formatStrip } from "./breakdown-view";
import { h } from "./dom";
import { resultNode } from "./output-view";

interface Preset {
  label: string;
  format: string;
  values: string[];
}

const PRESETS: readonly Preset[] = [
  { label: "Padding and signs", format: "[%-8.3f|%+d|%#x]", values: ["3.14159", "42", "255"] },
  { label: "Ties to even", format: "%.0f %.0f %.0f", values: ["0.5", "1.5", "2.5"] },
  { label: "Truncated integers", format: "%hhd %hd %lld", values: ["300", "70000", "-9223372036854775808"] },
  { label: "Three styles", format: "%e | %g | %a", values: ["0.1", "0.0001", "1.0"] },
  { label: "Strings", format: "[%8.3s|%-6c|%p]", values: ["abcdef", "x", "NULL"] },
  { label: "Widths from arguments", format: "[%*d|%-*d]", values: ["6", "42", "-6", "42"] },
  { label: "Unknown conversion", format: "[%-05.3y] then %d", values: ["7"] },
  { label: "Binary (C23)", format: "%#b %#o %#.0x", values: ["5", "8", "0"] },
];

const BUFFER = 4096;

const VERDICTS: Record<ReferenceVerdict, [BadgeKind, string, string | null]> = {
  same: ["same", "Identical to the reference", null],
  diff: ["diff", "Different from the reference", null],
  "no-reference": ["unverified", "musl is no reference here", "musl does not implement this, so comparing with it proves nothing. The hard cases in section 03 compare with glibc itself."],
  expected: ["unverified", "Expected difference: musl is not glibc", "musl implements this differently from glibc (see below). The hard cases in section 03 compare with glibc itself."],
};

const BONUS_NOTE =
  "Bonus: %b, %B, %S and %C come from bonus/. %S and %C follow glibc's meaning (%ls and %lc), not the subject's %S, which prints non printable characters in octal: that way they can be compared.";

interface Row {
  slot: ArgumentSlot;
  input: HTMLInputElement;
  nullBox: HTMLInputElement | null;
  error: HTMLElement;
}

function describeSlot(slot: ArgumentSlot): string {
  if (slot.role === "width") return `width of ${slot.spec.text}`;
  if (slot.role === "precision") return `precision of ${slot.spec.text}`;
  return slot.type === "count" ? `${slot.spec.text} stores the count here` : `value of ${slot.spec.text}`;
}

/** Free mode: a format typed by the visitor, its arguments, both results. */
export class PlaygroundView {
  readonly element: HTMLElement;
  private readonly format: HTMLInputElement;
  private readonly strip: HTMLElement;
  private readonly breakdown: HTMLElement;
  private readonly args: HTMLElement;
  private readonly results: HTMLElement;
  private rows: Row[] = [];

  constructor(
    private readonly module: PrintfModule,
    private readonly referenceName: string,
  ) {
    this.format = h("input", { id: "pg-format", class: "pg__format", type: "text", spellcheck: "false", autocomplete: "off", autocapitalize: "off", "aria-describedby": "pg-format-hint" });
    this.strip = h("div", { class: "pg__strip", "aria-hidden": "true" });
    this.breakdown = h("div", { class: "pg__breakdown" });
    this.args = h("div", { class: "pg__args" });
    this.results = h("div", { class: "pg__results", "aria-live": "polite" });
    this.format.addEventListener("input", () => this.rebuild([]));
    const presets = PRESETS.map((preset) => {
      const button = h("button", { class: "preset", type: "button" }, h("span", { class: "preset__label" }, preset.label), h("code", {}, preset.format));
      button.addEventListener("click", () => this.load(preset));
      return h("li", {}, button);
    });
    this.element = h(
      "div",
      { class: "pg__inner" },
      h(
        "div",
        { class: "pg__editor" },
        h("label", { class: "pg__label", for: "pg-format" }, "Format string"),
        this.format,
        h("p", { class: "pg__hint", id: "pg-format-hint" }, "Escapes such as \\n, \\t and \\x41 are read as in C."),
        this.strip,
        h("div", { class: "pg__presets" }, h("p", { class: "pg__label", id: "pg-presets" }, "Examples"), h("ul", { class: "presets", "aria-labelledby": "pg-presets" }, ...presets)),
      ),
      h("div", { class: "pg__work" }, h("fieldset", { class: "pg__fieldset" }, h("legend", { class: "pg__label" }, "Arguments"), this.args), this.results),
      h("section", { class: "pg__explain", "aria-labelledby": "pg-explain-title" }, h("h3", { id: "pg-explain-title" }, "What each specification asks for"), this.breakdown),
    );
    const first = PRESETS[0];
    if (first !== undefined) this.load(first);
  }

  load(preset: Preset): void {
    this.format.value = escapeText(preset.format);
    this.rebuild(preset.values);
  }

  private rebuild(values: readonly string[]): void {
    const previous = new Map(this.rows.map((row, index) => [`${index}:${row.slot.type}`, row]));
    const segments = parseFormat(unescapeText(this.format.value));
    const slots = argumentSlots(segments);
    this.strip.replaceChildren(formatStrip(segments));
    this.breakdown.replaceChildren(breakdownList(segments));
    this.rows = slots.map((slot, index) => {
      const kept = previous.get(`${index}:${slot.type}`);
      return this.row(slot, index, values[index] ?? kept?.input.value ?? defaultText(slot), kept?.nullBox?.checked ?? values[index] === "NULL");
    });
    this.args.replaceChildren(...(this.rows.length === 0 ? [h("p", { class: "pg__none" }, "This format reads no argument.")] : this.rows.map((row) => row.input.closest(".arg") ?? row.input)));
    this.run();
  }

  private row(slot: ArgumentSlot, index: number, text: string, isNull: boolean): Row {
    const id = `pg-arg-${index}`;
    const input = h("input", { id, class: "arg__input", type: "text", spellcheck: "false", autocomplete: "off", "aria-describedby": `${id}-error` });
    input.value = slot.type === "count" ? "" : text;
    if (slot.type === "count") input.readOnly = true;
    input.addEventListener("input", () => this.run());
    const canBeNull = slot.type === "string" || slot.type === "wstring" || slot.type === "pointer";
    const nullBox = canBeNull ? h("input", { type: "checkbox", class: "arg__null-box", id: `${id}-null` }) : null;
    if (nullBox !== null) {
      nullBox.checked = isNull;
      input.disabled = isNull;
      nullBox.addEventListener("change", () => {
        input.disabled = nullBox.checked;
        this.run();
      });
    }
    const error = h("p", { class: "arg__error", id: `${id}-error` });
    h(
      "div",
      { class: "arg" },
      h("label", { class: "arg__label", for: id }, h("span", { class: "arg__index" }, String(index + 1)), h("span", { class: "chip__type" }, typeLabel(slot.type)), h("span", { class: "arg__role" }, describeSlot(slot))),
      h("div", { class: "arg__field" }, input, nullBox === null ? null : h("label", { class: "arg__null", for: `${id}-null` }, nullBox, "NULL")),
      error,
    );
    return { slot, input, nullBox, error };
  }

  private values(): ArgValue[] | null {
    const values: ArgValue[] = [];
    let valid = true;
    for (const row of this.rows) {
      const input: ArgumentInput = { text: row.input.value, isNull: row.nullBox?.checked ?? false };
      const parsed = parseArgument(row.slot, input);
      row.error.textContent = parsed.ok ? "" : parsed.error;
      row.input.setAttribute("aria-invalid", String(!parsed.ok));
      if (parsed.ok) values.push(parsed.value);
      else valid = false;
    }
    return valid ? values : null;
  }

  private run(): void {
    const values = this.values();
    if (values === null) {
      this.results.replaceChildren(h("p", { class: "pg__waiting" }, "Fix the highlighted argument to see the output."));
      return;
    }
    const format = latin1(unescapeText(this.format.value));
    const mine = runFormat(this.module, "mine", format, values, BUFFER);
    const reference = runFormat(this.module, "reference", format, values, BUFFER);
    const counts = this.rows.filter((row) => row.slot.type === "count");
    counts.forEach((row, index) => (row.input.value = String(mine.counts[index] ?? "")));
    const segments = parseFormat(unescapeText(this.format.value));
    const notes = muslNotes(segments, argumentSlots(segments), values);
    const verdict = referenceVerdict(compareResults(mine, reference).identical, notes);
    const [kind, label, explanation] = VERDICTS[verdict];
    // Without a valid reference, no byte is marked as different.
    const compared = verdict !== "no-reference";
    const parts: HTMLElement[] = [h("div", { class: "pg__verdict" }, badge(kind, label), explanation === null ? null : h("p", {}, explanation))];
    if (usesBonus(segments)) parts.push(h("p", { class: "pg__bonus" }, BONUS_NOTE));
    this.results.replaceChildren(
      ...parts,
      h(
        "div",
        { class: "case__results" },
        resultNode({ title: "my_printf", detail: "WebAssembly, this tab", result: mine, other: compared ? reference : null, mine: true }),
        resultNode({ title: this.referenceName, detail: "the C library of this build", result: reference, other: compared ? mine : null }),
      ),
      notes.length === 0
        ? h("p", { class: "pg__notes-none" }, "No known difference between musl and glibc for this format.")
        : h("div", { class: "pg__notes" }, h("p", {}, h("strong", {}, "Where musl and glibc differ:"), " the hard cases in section 03 use glibc itself for these."), h("ul", {}, ...notes.map((note) => h("li", {}, h("code", {}, escapeText(note.spec)), " ", note.text)))),
    );
  }
}
