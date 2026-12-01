import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-600.css";
import "./styles/main.css";
import type { Component, ThirdParty } from "../scripts/third-party.ts";
import { h } from "./ui/dom";

/** Written by scripts/third-party.ts at each build; a dev server without it says so. */
const generated = import.meta.glob<ThirdParty>("./generated/third-party.json", { eager: true, import: "default" });
const list = Object.values(generated)[0] ?? null;

function componentCard(component: Component): HTMLElement {
  return h(
    "article",
    { class: "tp__item" },
    h("h3", {}, component.name),
    h("p", { class: "tags" }, h("span", { class: "tag" }, component.version), h("span", { class: "tag tag--accent" }, component.license)),
    h("p", {}, component.role),
    h("a", { class: "tp__link", href: component.url, target: "_blank", rel: "noopener noreferrer" }, `${component.url.replace(/^https:\/\//, "")} (opens in a new tab)`),
    h("details", { class: "tp__license" }, h("summary", {}, `Licence text of ${component.name}`), h("pre", { tabindex: "0" }, component.text)),
  );
}

function group(id: string, title: string, intro: string, components: Component[]): HTMLElement {
  return h("section", { class: "tp__group", "aria-labelledby": id }, h("h2", { id }, title), h("p", {}, intro), h("div", { class: "tp__list" }, ...components.map(componentCard)));
}

function render(data: ThirdParty): HTMLElement {
  const of = (origin: Component["origin"]) => data.components.filter((component) => component.origin === origin);
  return h(
    "div",
    { class: "tp__groups" },
    group("tp-wasm", "Compiled into the WebAssembly module", "Emscripten builds my_printf for the browser and links in part of its own C library, used as the reference of free mode.", of("webassembly")),
    group("tp-npm", "Bundled into the page from npm", "The packages the page depends on, and the helpers the bundler adds to its scripts, read from package-lock.json.", of("npm")),
    h("section", { class: "tp__group", "aria-labelledby": "tp-data" }, h("h2", { id: "tp-data" }, "Not shipped"), h("ul", { class: "tp__notes" }, ...data.notShipped.map((line) => h("li", {}, line)))),
  );
}

const app = document.getElementById("third-party-app");
app?.replaceChildren(list === null ? h("p", { class: "loading", role: "alert" }, "This build has no third-party list: run npm run build.") : render(list));
