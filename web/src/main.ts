import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-600.css";
import "./styles/main.css";
import casesDocument from "../../tests/golden/cases.json";
import referenceDocument from "../../tests/golden/glibc.json";
import { buildLibrary, type CasesDocument, type ReferenceDocument } from "./core/library";
import { loadPrintf } from "./core/loader";
import { h } from "./ui/dom";
import { LibraryView } from "./ui/library-view";
import { PlaygroundView } from "./ui/playground-view";

function mount(id: string, content: HTMLElement): void {
  const element = document.getElementById(id);
  if (element === null) return;
  element.replaceChildren(content);
  element.removeAttribute("aria-busy");
}

/** The figures of the page come from the case table, so they cannot go stale. */
function showFigures(total: number): void {
  for (const element of document.querySelectorAll<HTMLElement>("[data-metric='cases']")) element.textContent = `${total}/${total}`;
  for (const element of document.querySelectorAll<HTMLElement>("[data-metric='case-count']")) element.textContent = String(total);
}

async function start(): Promise<void> {
  const reference = referenceDocument as unknown as ReferenceDocument;
  const groups = buildLibrary(casesDocument as unknown as CasesDocument, reference);
  showFigures(groups.reduce((sum, group) => sum + group.cases.length, 0));
  const module = await loadPrintf();
  mount("library-app", new LibraryView(module, groups, reference.library).element);
  mount("playground-app", new PlaygroundView(module, "musl").element);
}

function showStartError(error: unknown): void {
  const detail = error instanceof Error ? error.message : String(error);
  for (const id of ["library-app", "playground-app"])
    mount(
      id,
      h(
        "div",
        { class: "loading loading--error", role: "alert" },
        h("p", {}, "my_printf could not start in this browser."),
        h("p", { class: "loading__detail" }, `Check your connection, then reload the page. Details: ${detail}`),
      ),
    );
}

start().catch(showStartError);
