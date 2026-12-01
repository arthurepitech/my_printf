import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-600.css";
import "./styles/main.css";
import casesDocument from "../../tests/golden/cases.json";
import referenceDocument from "../../tests/golden/glibc.json";
import allowedText from "../../subject/allowed-functions.txt?raw";
import { buildLibrary, recordingStatus, type CasesDocument, type NativeDocument, type ReferenceDocument } from "./core/library";
import { loadPrintf } from "./core/loader";
import { parseAllowed, subjectCheck } from "./core/subject";
import { h } from "./ui/dom";
import { LibraryView } from "./ui/library-view";
import { PlaygroundView } from "./ui/playground-view";
import { renderAllowed, renderSubjectCheck } from "./ui/subject-view";

function mount(id: string, content: HTMLElement): void {
  const element = document.getElementById(id);
  if (element === null) return;
  element.replaceChildren(content);
  element.removeAttribute("aria-busy");
}

/**
 * my_printf's x86-64 recording exists only in builds made after make native
 * (the CI always runs it): a missing file is a case the page must report.
 */
const nativeFiles = import.meta.glob<NativeDocument>("../../tests/golden/native.json", { eager: true, import: "default" });
const nativeDocument = Object.values(nativeFiles)[0] ?? null;

/** Written by make functions (ci/check-functions.sh), in the same CI run as the build. */
const functionsFiles = import.meta.glob<unknown>("../../ci/functions.json", { eager: true, import: "default" });

/** Needs no WebAssembly: shown even when the module cannot start. */
function showSubject(): void {
  document.getElementById("subject-allowed")?.replaceChildren(renderAllowed(parseAllowed(allowedText)));
  document.getElementById("subject-check")?.replaceChildren(renderSubjectCheck(subjectCheck(Object.values(functionsFiles)[0] ?? null, __BUILD_COMMIT__)));
}

/** The figures of the page come from the case table, so they cannot go stale. */
function showFigures(total: number): void {
  for (const element of document.querySelectorAll<HTMLElement>("[data-metric='cases']")) element.textContent = `${total}/${total}`;
  for (const element of document.querySelectorAll<HTMLElement>("[data-metric='case-count']")) element.textContent = String(total);
}

async function start(): Promise<void> {
  const reference = referenceDocument as unknown as ReferenceDocument;
  const groups = buildLibrary(casesDocument as unknown as CasesDocument, reference, nativeDocument, __BUILD_COMMIT__);
  showFigures(groups.reduce((sum, group) => sum + group.cases.length, 0));
  const module = await loadPrintf();
  const status = recordingStatus(nativeDocument, __BUILD_COMMIT__);
  mount("library-app", new LibraryView(module, groups, reference.library, status).element);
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

showSubject();
start().catch(showStartError);
