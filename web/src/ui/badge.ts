import { h } from "./dom";

export type BadgeKind = "same" | "diff" | "native" | "pending";

const TEXT: Record<BadgeKind, string> = {
  same: "Identical",
  diff: "Different",
  native: "x86-64 only",
  pending: "Not run yet",
};

export function badge(kind: BadgeKind, text = TEXT[kind]): HTMLElement {
  return h("span", { class: `badge badge--${kind}` }, text);
}
