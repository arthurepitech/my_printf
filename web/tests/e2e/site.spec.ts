import { expect, test, type Page } from "@playwright/test";
import { execFileSync } from "node:child_process";
import { existsSync, readFileSync } from "node:fs";

const cases = JSON.parse(readFileSync(new URL("../../../tests/golden/cases.json", import.meta.url), "utf8")) as {
  groups: { cases: { native?: string }[] }[];
};
const allCases = cases.groups.flatMap((group) => group.cases);
const nativeOnly = allCases.filter((item) => "native" in item).length;
const runHere = allCases.length - nativeOnly;

/** my_printf's x86-64 recording, made by make native before the build (always in CI). */
const nativeFile = new URL("../../../tests/golden/native.json", import.meta.url);
const native = existsSync(nativeFile) ? (JSON.parse(readFileSync(nativeFile, "utf8")) as { commit: string }) : null;
if (native === null && process.env.CI) throw new Error("the CI must build the site after make native");

/** The commit the site was built from, worked out as vite.config.ts does. */
function buildCommit(): string {
  if (process.env.GITHUB_SHA !== undefined) return process.env.GITHUB_SHA;
  try {
    return execFileSync("git", ["describe", "--always", "--dirty", "--abbrev=40"], { encoding: "utf8" }).trim();
  } catch (error) {
    console.warn(`no git commit for this build: ${error instanceof Error ? error.message : String(error)}`);
    return "";
  }
}
const build = buildCommit();
/** A recording counts only for the very commit built, without local changes. */
const nativeCurrent = native !== null && native.commit === build && !build.endsWith("-dirty");
if (!nativeCurrent && process.env.CI) throw new Error("the CI must record my_printf for the commit it builds");

/** The check of the subject's rules, made by make functions before the build (always in CI). */
const functionsFile = new URL("../../../ci/functions.json", import.meta.url);
if (!existsSync(functionsFile) && process.env.CI) throw new Error("the CI must build the site after make functions");

const SUBJECT_URL = "https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-1/B-CPE-101/My_Printf/my_printf/my_printf.pdf";
const SUBJECT_NAME = "The Epitech subject: PDF in Studio-17/Epitech-Subjects on GitHub";
const subjectLink = (page: Page) => page.getByRole("list", { name: "Elsewhere" }).getByRole("link").first();

const library = (page: Page) => page.locator("#library-app");
const playground = (page: Page) => page.locator("#playground-app");

async function horizontalOverflow(page: Page): Promise<number> {
  return page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth);
}

/** Output text as the page writes it: a visible dot and a word for screen readers per space. */
function shown(text: string): string {
  return text.replaceAll(" ", "· space ");
}

async function typeFormat(page: Page, format: string): Promise<void> {
  await page.getByLabel("Format string").fill(format);
}

test.describe("once loaded", () => {
  test.beforeEach(async ({ page }) => {
    await page.goto("/");
    await expect(library(page).locator(".case").first()).toBeVisible();
  });

  test("shows the first topic, every case identical to glibc", async ({ page }) => {
    await expect(library(page).getByRole("heading", { name: "Text, %% and the return value" })).toBeVisible();
    await expect(library(page).locator(".case .badge--same")).toHaveCount(10);
    await expect(library(page).locator(".badge--diff")).toHaveCount(0);
  });

  test("runs the whole library in the browser, all green", async ({ page }) => {
    await page.getByRole("button", { name: "Run every case" }).click();
    const summary = page.getByRole("status");
    if (native === null) {
      await expect(summary).toContainText(new RegExp(`^${runHere} of ${allCases.length} cases identical to glibc: ${runHere} run live`));
      await expect(summary).toContainText(`${nativeOnly} more are not verified: this build has no x86-64 recording`);
    } else if (!nativeCurrent) {
      await expect(summary).toContainText(new RegExp(`^${runHere} of ${allCases.length} cases identical to glibc: ${runHere} run live`));
      await expect(summary).toContainText(`${nativeOnly} more are not verified: the x86-64 recording is from commit ${native.commit.slice(0, 7)}, not this build`);
    } else {
      await expect(summary).toContainText(new RegExp(`^${allCases.length} of ${allCases.length} cases identical to glibc: ${runHere} run live in this tab`));
      await expect(summary).toContainText(`${nativeOnly} from the x86-64 recording of this commit (${native.commit.slice(0, 7)})`);
    }
    await expect(library(page).locator(".topic--diff")).toHaveCount(0);
    await expect(library(page).locator(".topic--same")).toHaveCount(cases.groups.length);
  });

  test("opens a topic from the keyboard and shows its cases", async ({ page }) => {
    const topic = page.getByRole("button", { name: /^Fixed point: %f and %F/ });
    await topic.focus();
    await page.keyboard.press("Enter");
    await expect(topic).toHaveAttribute("aria-pressed", "true");
    await expect(library(page).getByRole("heading", { name: "Fixed point: %f and %F", level: 3 })).toBeVisible();
    const tie = library(page).locator(".case").filter({ hasText: 'printf("[%.0f]", 2.5)' });
    await expect(tie.locator(".result").first()).toContainText("[2]");
    await expect(tie.locator(".badge--same")).toBeVisible();
  });

  test("shows my_printf's x86-64 recording where WebAssembly cannot run it", async ({ page }) => {
    await page.getByRole("button", { name: /^Long double: L/ }).click();
    const hex = library(page).locator(".case").filter({ hasText: 'printf("[%La]", 1.0L)' });
    await expect(hex).toContainText("Not run live in this tab: WebAssembly has no x87 80 bit long double");
    const mine = hex.locator(".result").first();
    if (native === null) {
      await expect(hex.locator(".badge--unverified")).toHaveText("Not verified");
      await expect(mine).toContainText("no x86-64 recording");
      return;
    }
    if (!nativeCurrent) {
      await expect(hex.locator(".badge--unverified")).toHaveText("Not verified");
      await expect(mine).toContainText("not this build");
      return;
    }
    await expect(hex.locator(".badge--same")).toHaveText("Identical");
    await expect(hex.getByText("x86-64 recording", { exact: true })).toBeVisible();
    await expect(mine).toContainText(`recorded on x86-64 for this commit (${native.commit.slice(0, 7)})`);
    await expect(mine.locator(".result__bytes")).toHaveText("[0x8p-3]");
    await expect(hex.locator(".result").nth(1).locator(".result__bytes")).toHaveText("[0x8p-3]");
  });

  test("finds the arguments of a typed format and runs it", async ({ page }) => {
    await typeFormat(page, "[%5.1f|%-4d|%s]");
    await expect(playground(page).getByLabel(/value of %5\.1f/)).toHaveValue("3.14159");
    await playground(page).getByLabel(/value of %-4d/).fill("7");
    await playground(page).getByLabel(/value of %s/).fill("ok");
    const mine = playground(page).locator(".result").first();
    await expect(mine.locator(".result__bytes")).toHaveText(shown("[  3.1|7   |ok]"));
    await expect(playground(page).locator(".pg__verdict")).toContainText("Identical to the reference");
    await expect(playground(page).locator(".spec-card")).toHaveCount(3);
  });

  test("says why an argument is refused", async ({ page }) => {
    await typeFormat(page, "%hhd");
    await playground(page).getByLabel(/value of %hhd/).fill("4294967296");
    await expect(playground(page).getByText("Does not fit in a int here (32 bits).")).toBeVisible();
    await expect(playground(page)).toContainText("Fix the highlighted argument");
  });

  test("warns where the browser's C library is not glibc", async ({ page }) => {
    await typeFormat(page, "[%p]");
    await playground(page).getByLabel("NULL").check();
    await expect(playground(page).locator(".result").first()).toContainText("[(nil)]");
    await expect(playground(page).locator(".pg__notes")).toContainText("glibc prints (nil), musl prints 0");
  });

  test("does not compare errno, which the subject forbids", async ({ page }) => {
    await page.getByRole("button", { name: /^Limits and errors/ }).click();
    const failing = library(page).locator(".case").filter({ hasText: "abc%2147483648d" });
    await expect(failing.locator(".badge--same")).toBeVisible();
    await expect(failing.locator(".result").first()).toContainText("not compared: the subject forbids the C library, errno included");
    await expect(failing.locator(".result").nth(1)).toContainText("EOVERFLOW");
  });

  test("tags the bonus cases and says that musl is no reference for them", async ({ page }) => {
    await page.getByRole("button", { name: /^Unsigned, octal, hexadecimal and binary/ }).click();
    const binary = library(page).locator(".case").filter({ hasText: 'printf("[%b]"' }).first();
    await expect(binary.getByText("bonus", { exact: true })).toBeVisible();
    await expect(binary.locator(".badge--same")).toBeVisible();
    await typeFormat(page, "[%b]");
    await playground(page).getByLabel(/value of %b/).fill("5");
    await expect(playground(page).locator(".result__bytes").first()).toHaveText("[101]");
    await expect(playground(page).locator(".pg__verdict")).toContainText("musl is no reference here");
    await expect(playground(page).locator(".pg__verdict .badge--diff")).toHaveCount(0);
    await expect(playground(page).locator(".result .is-diff")).toHaveCount(0);
    await expect(playground(page).locator(".pg__bonus")).toContainText("follow glibc's meaning");
  });

  test("loads an example and stores the count of %n", async ({ page }) => {
    await page.getByRole("button", { name: /^Ties to even/ }).click();
    await expect(page.getByLabel("Format string")).toHaveValue("%.0f %.0f %.0f");
    await expect(playground(page).locator(".result__bytes").first()).toHaveText(shown("0 2 2"));
    await typeFormat(page, "abc%n");
    await expect(playground(page).getByLabel(/stores the count/)).toHaveValue("3");
  });

  test("fits the screen without horizontal scrolling", async ({ page }) => {
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
  });

  test("keeps every control at least 44 px high", async ({ page }) => {
    const controls = page.locator(".topbar a, .button, .topic, .preset, .arg__null");
    const heights = await controls.evaluateAll((elements) =>
      elements.filter((element) => element.getClientRects().length > 0).map((element) => element.getBoundingClientRect().height),
    );
    expect(heights.length).toBeGreaterThan(20);
    for (const height of heights) expect(height).toBeGreaterThanOrEqual(44);
  });
});

test.describe("on a 360 px wide phone", () => {
  test.use({ viewport: { width: 360, height: 780 } });

  test("never scrolls sideways, even on long outputs", async ({ page }) => {
    // The heaviest test: the whole library, three topics and a long format.
    test.setTimeout(60_000);
    await page.goto("/");
    await page.getByRole("button", { name: "Run every case" }).click();
    for (const topic of ["Limits and errors", "Fixed point: %f and %F", "Length modifiers: hh, h, l, ll, j, z, t, wN"]) {
      await page.getByRole("button", { name: new RegExp(`^${topic.replace(/[()%*.]/g, "\\$&")}`) }).click();
      expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
    }
    await typeFormat(page, "%s".repeat(40));
    expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
  });
});

test.describe("accessibility", () => {
  test("turns smooth scrolling off when motion is reduced", async ({ page }) => {
    await page.emulateMedia({ reducedMotion: "reduce" });
    await page.goto("/");
    expect(await page.evaluate(() => getComputedStyle(document.documentElement).scrollBehavior)).toBe("auto");
  });

  test("starts with a skip link to the case library", async ({ page }) => {
    await page.goto("/");
    await page.keyboard.press("Tab");
    await expect(page.getByRole("link", { name: "Skip to the case library" })).toBeFocused();
  });
});

test.describe("while loading", () => {
  test("says what to do when my_printf cannot be downloaded", async ({ page }) => {
    await page.route("**/*.wasm", (route) => route.abort());
    await page.goto("/");
    await expect(page.getByRole("alert").first()).toContainText("my_printf could not start in this browser.");
    await expect(page.getByRole("alert").first()).toContainText("Check your connection, then reload the page.");
  });
});

test("the header links to the subject, the source code and LinkedIn, in a new tab", async ({ page }) => {
  await page.goto("/");
  const subject = subjectLink(page);
  const github = page.getByRole("link", { name: /Source code on GitHub/ });
  const linkedin = page.getByRole("link", { name: /on LinkedIn/ });
  await expect(subject).toHaveAccessibleName(SUBJECT_NAME);
  await expect(subject).toHaveAttribute("href", SUBJECT_URL);
  await expect(github).toHaveAttribute("href", "https://github.com/arthurepitech/my_printf");
  await expect(linkedin).toHaveAttribute("href", "https://www.linkedin.com/in/arthur-dossantos-tech/");
  expect((await subject.boundingBox())?.height).toBe(44);
  for (const link of [subject, github, linkedin]) {
    await expect(link).toHaveAttribute("target", "_blank");
    await expect(link).toHaveAttribute("rel", "noopener noreferrer");
    const box = await link.boundingBox();
    expect(box?.width).toBeGreaterThanOrEqual(44);
    expect(box?.height).toBeGreaterThanOrEqual(44);
  }
});

test("keeps the Subject label below 480 px wide only for screen readers", async ({ page }) => {
  await page.setViewportSize({ width: 360, height: 780 });
  await page.goto("/");
  const box = await subjectLink(page).boundingBox();
  expect(box?.width).toBe(44);
  await expect(subjectLink(page)).toHaveAccessibleName(SUBJECT_NAME);
});

test.describe("the subject's rules", () => {
  test.beforeEach(async ({ page }) => {
    await page.goto("/");
  });

  test("come first, before the playground, and link to the same subject", async ({ page }) => {
    const sections = await page.locator("main > .section").evaluateAll((elements) => elements.map((element) => element.id));
    expect(sections[0]).toBe("rules");
    expect(sections.indexOf("rules")).toBeLessThan(sections.indexOf("playground"));
    const read = page.getByRole("link", { name: "Read the subject" });
    await expect(read).toHaveAttribute("href", SUBJECT_URL);
    await expect(read).toHaveAttribute("rel", "noopener noreferrer");
  });

  test("list the six functions the subject authorizes", async ({ page }) => {
    const allowed = page.getByRole("list", { name: "Authorized functions" }).getByRole("listitem");
    await expect(allowed).toHaveText(["va_start", "va_end", "va_arg", "malloc", "free", "write"]);
  });

  test("never show a green state unless the check proves this very build", async ({ page }) => {
    const check = page.locator("#subject-check .check");
    const state = await check.getAttribute("data-state");
    if (process.env.CI) expect(state).toBe("verified");
    expect(["verified", "failed", "stale", "missing"]).toContain(state);
    if (state === "verified") {
      await expect(check).toHaveClass(/check--ok/);
      await expect(check).toContainText("1 function imported, all authorized by the subject");
      await expect(page.getByRole("list", { name: "Functions imported by libmy.a" }).getByRole("listitem")).toHaveText(["write authorized by the subject"]);
    } else {
      await expect(check).not.toHaveClass(/check--ok/);
      await expect(check).toContainText(/Not verified|Failed/);
    }
  });
});

test.describe("third-party software", () => {
  const headerLinks = (page: Page) =>
    page.getByRole("list", { name: "Elsewhere" }).getByRole("link").evaluateAll((links) => links.map((link) => [link.getAttribute("href"), link.getAttribute("aria-label")]));

  test("the footer links to what the page ships, with the licence texts", async ({ page }) => {
    await page.goto("/");
    await page.getByRole("contentinfo").getByRole("link", { name: "Third-party software" }).click();
    await expect(page).toHaveURL(/third-party\.html$/);
    await expect(page.getByRole("heading", { level: 1 })).toHaveText("Third-party software");
    for (const name of ["Emscripten runtime", "musl libc", "dlmalloc", "@fontsource-variable/inter", "@fontsource/jetbrains-mono", "rolldown", "vite"])
      await expect(page.getByRole("main").getByRole("link", { name, exact: true })).toBeVisible();
    await expect(page.locator("#emscripten-runtime pre")).toContainText("Permission is hereby granted");
    await expect(page.locator("#musl-libc pre")).toContainText("Rich Felker");
    await expect(page.locator("#fontsource-jetbrains-mono pre")).toContainText("SIL OPEN FONT LICENSE");
    await expect(page.locator("#dlmalloc")).toContainText("Released to the public domain");
    await expect(page.getByRole("main")).toContainText("none of its code");
  });

  test("renders the header with the home page's fonts, without a script", async ({ page }) => {
    const header = async (path: string) => {
      await page.goto(path);
      await page.evaluate(() => document.fonts.ready);
      return page.locator(".brand__name").evaluate((name) => {
        const style = getComputedStyle(name);
        const loaded = [...document.fonts].filter((face) => face.status === "loaded").map((face) => face.family.replace(/"/g, ""));
        return { family: style.fontFamily, size: style.fontSize, weight: style.fontWeight, width: name.getBoundingClientRect().width, inter: loaded.includes("Inter Variable") };
      });
    };
    const home = await header("/");
    expect(home.inter).toBe(true);
    expect(await header("/third-party.html")).toEqual(home);
    await page.evaluate(() => document.fonts.ready);
    expect(await page.evaluate(() => [...document.fonts].some((face) => face.family.replace(/"/g, "") === "JetBrains Mono" && face.status === "loaded"))).toBe(true);
    await expect(page.locator("script")).toHaveCount(0);
  });

  test("keeps the full header, and the back row under it at the left of the content", async ({ page }) => {
    await page.goto("/");
    const home = await headerLinks(page);
    await page.goto("/third-party.html");
    expect(await headerLinks(page)).toEqual(home);
    const back = page.getByRole("link", { name: "Back to the demo" });
    await expect(page.locator(".page > *").first()).toHaveClass("back-row");
    const [header, button, content] = await Promise.all([page.locator(".topbar").boundingBox(), back.boundingBox(), page.getByRole("main").boundingBox()]);
    expect(button?.x).toBe(content?.x);
    expect(button?.y).toBeGreaterThan((header?.y ?? 0) + (header?.height ?? 0));
    expect(button?.y).toBeLessThan(content?.y ?? 0);
    expect(button?.height).toBe(44);
    await back.click();
    await expect(page.getByRole("heading", { level: 1 })).toHaveText("my_printf");
  });
});

test.describe("third-party software on small screens", () => {
  for (const width of [360, 320]) {
    test.describe(`${width} px wide`, () => {
      test.use({ viewport: { width, height: 740 } });

      test("shows the header, the back row, and no sideways scrolling", async ({ page }) => {
        await page.goto("/third-party.html");
        for (const name of [/The Epitech subject/, /Source code on GitHub/, /on LinkedIn/]) await expect(page.getByRole("link", { name })).toBeVisible();
        const back = page.getByRole("link", { name: "Back to the demo" });
        await expect(back).toBeVisible();
        const box = await back.boundingBox();
        expect(box?.height).toBe(44);
        // Under 360 px only the icon shows, in a 44 px square; the name stays.
        if (width < 360) expect(box?.width).toBe(44);
        else await expect(back.getByText("Back", { exact: true })).toBeVisible();
        expect(await horizontalOverflow(page)).toBeLessThanOrEqual(0);
      });
    });
  }
});

test.describe("the header over scrolling content", () => {
  for (const path of ["/", "/third-party.html"])
    test(`stays fully opaque on ${path}`, async ({ page }) => {
      await page.goto(path);
      await page.evaluate(() => window.scrollTo(0, 1500));
      await expect.poll(() => page.evaluate(() => window.scrollY)).toBeGreaterThan(0);
      const header = await page.locator(".topbar").evaluate((element) => {
        const { backgroundColor } = getComputedStyle(element);
        const channels = backgroundColor.match(/[\d.]+/g) ?? [];
        const box = element.getBoundingClientRect();
        const top = document.elementFromPoint(box.width / 2, box.height / 2);
        return { alpha: channels.length === 4 ? Number(channels[3]) : 1, onTop: top !== null && element.contains(top) };
      });
      expect(header).toEqual({ alpha: 1, onTop: true });
    });
});

/** The policy nginx sends in production: no inline code, nothing from elsewhere. */
const CSP =
  "default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; style-src 'self'; img-src 'self' data:; font-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";

test("works under the production Content Security Policy", async ({ page }) => {
  const problems: string[] = [];
  page.on("console", (message) => {
    if (message.type() === "error" || /Content Security Policy/i.test(message.text())) problems.push(message.text());
  });
  page.on("pageerror", (error) => problems.push(error.message));
  await page.route("**/*", async (route) => {
    const response = await route.fetch();
    await route.fulfill({ response, headers: { ...response.headers(), "content-security-policy": CSP } });
  });
  await page.goto("/");
  await page.getByRole("button", { name: "Run every case" }).click();
  await expect(page.getByRole("status")).toContainText(`${runHere} run live in this tab`);
  await typeFormat(page, "[%5.2f|%p]");
  await expect(page.locator(".pg__verdict")).toBeVisible();
  await page.goto("/third-party.html");
  await expect(page.locator(".legal__licence").first()).toBeVisible();
  expect(problems).toEqual([]);
});
