import { shortCommit } from "../core/outcome";
import { importsSummary, type FunctionsDocument, type LibraryImports, type SubjectCheck } from "../core/subject";
import { h } from "./dom";

function statusLine(check: SubjectCheck): HTMLElement {
  switch (check.state) {
    case "verified":
      return h("p", { class: "check__status" }, h("span", { class: "check__badge" }, "Verified"), `for this commit (${shortCommit(check.document.commit)})`);
    case "failed":
      return h("p", { class: "check__status" }, h("span", { class: "check__badge" }, "Failed"), `the check found a rule broken, for commit ${shortCommit(check.document.commit)}`);
    case "stale":
      return h(
        "p",
        { class: "check__status" },
        h("span", { class: "check__badge" }, "Not verified"),
        `the check was recorded for commit ${shortCommit(check.document.commit)}, not for this build (${shortCommit(check.build)})`,
      );
    case "missing":
      return h("p", { class: "check__status" }, h("span", { class: "check__badge" }, "Not verified"), "this build has no recording of the check, so nothing is shown as verified");
  }
}

function functionChip(entry: LibraryImports["imports"][number]): HTMLElement {
  const allowed = entry.verdict === "authorized";
  return h(
    "li",
    { class: `fn ${allowed ? "fn--allowed" : "fn--refused"}` },
    h("span", { class: "fn__name" }, entry.name),
    h("span", { class: "fn__verdict" }, allowed ? " authorized by the subject" : " not authorized by the subject"),
  );
}

function libraryBlock(library: LibraryImports): HTMLElement {
  return h(
    "div",
    { class: "check__library" },
    h("h4", {}, library.name === "libmy.a" ? "libmy.a (the delivery)" : `${library.name} (the bonus)`),
    h("p", { class: "check__summary" }, importsSummary(library)),
    h("ul", { class: "check__functions", "aria-label": `Functions imported by ${library.name}` }, ...library.imports.map(functionChip)),
    library.startup.length === 0
      ? null
      : h(
          "p",
          { class: "check__note" },
          `Also listed by nm, apart: ${library.startup.join(", ")}. The compiler and the linker add these symbols; the sources call none of them.`,
        ),
  );
}

function builtWith({ os, image, compiler, arch }: FunctionsDocument["runner"]): string {
  const where = image === "" ? "outside the reference image" : `in the reference image ${image}`;
  return `Built with the Makefiles and their own flags on ${os} (${arch}), ${where}, with ${compiler}.`;
}

/** What CI saw in the compiled libraries; green only when it proves this very build. */
export function renderSubjectCheck(check: SubjectCheck): HTMLElement {
  const tone = check.state === "verified" ? "ok" : check.state === "failed" ? "error" : "pending";
  const root = h("div", { class: `check check--${tone}`, "data-state": check.state }, statusLine(check));
  if (check.state === "missing") return root;
  const { document } = check;
  const rules = Object.entries(document.makefile).map(([rule, works]) =>
    h("li", { class: `fn ${works ? "fn--allowed" : "fn--refused"}` }, h("span", { class: "fn__name" }, `make ${rule}`), h("span", { class: "fn__verdict" }, works ? " works" : " broken")),
  );
  root.append(
    ...document.libraries.map(libraryBlock),
    h("h4", {}, "Makefile rules"),
    h("ul", { class: "check__rules", "aria-label": "Makefile rules" }, ...rules),
    h("h4", {}, "va_copy"),
    h(
      "p",
      { class: "check__note" },
      document.va_copy.length === 0
        ? "Absent from the sources, comments aside. nm cannot see it, since it is a macro: the check reads the code."
        : `Found in ${document.va_copy.join(", ")}.`,
    ),
    h("p", { class: "check__meta" }, builtWith(document.runner)),
  );
  return root;
}

/** The functions the subject authorizes, as tags. */
export function renderAllowed(names: readonly string[]): HTMLElement {
  return h("ul", { class: "tags", "aria-label": "Authorized functions" }, ...names.map((name) => h("li", { class: "tag" }, name)));
}
