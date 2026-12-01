import { h } from "./dom";

export type BadgeKind = "same" | "diff" | "unverified";

const TEXT: Record<BadgeKind, string> = {
  same: "Identical",
  diff: "Different",
  unverified: "Not verified",
};

export function badge(kind: BadgeKind, text = TEXT[kind]): HTMLElement {
  return h("span", { class: `badge badge--${kind}` }, text);
}
