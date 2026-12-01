# Web playground

my_printf compiled to WebAssembly, next to glibc. Live at
[printf.adsdevelopment.site](https://printf.adsdevelopment.site).

```bash
make build   # Emscripten (in Docker), npm install, then vite build into dist/
make test    # typecheck, Vitest (unit + WebAssembly against glibc), Playwright
npm run dev  # local server with hot reload
```

| Folder | Content |
|---|---|
| `wasm/` | The C entry points of the module: my_printf's engine (the bonus build, writing into memory) and the C library's vsnprintf on one argument buffer |
| `src/core/` | Format parser, plain language explanations, argument layout in linear memory, case library, x86-64 recording, subject check, musl notes |
| `src/ui/` | Case library, free mode, format breakdown; DOM built with `textContent` only |
| `src/styles/` | One mobile first stylesheet: tokens (colours, type scale, spacing), breakpoints at 600, 900 and 1100 px |
| `tests/` | `unit/`, `integration/` (the WebAssembly build against glibc's results), `e2e/` (Playwright, desktop and mobile, no horizontal scroll at 360 px) |
| `third-party/`, `scripts/third-party.ts`, `third-party.html` | What the page ships that the project did not write. The build reads the npm packages from the bundle (versions and licences from `package-lock.json`, texts from `node_modules`) and the WebAssembly side from `third-party/components.json`, fills the "Third-party software" page, and fails when `../THIRD-PARTY.md` no longer lists the same components and licences; an npm version bump passes. `npm run third-party` rewrites it |

The case library reads `tests/golden/cases.json` and `tests/golden/glibc.json`, which the
continuous integration records with glibc 2.41 on x86-64. Cases whose arguments do not exist
in wasm32 (64 bit `long`, `size_t` or pointers, the x87 layout of `%La`) show my_printf's
results from `tests/golden/native.json`, recorded on x86-64 by `make native`; the page says so
when that recording is missing or from another commit. errno is not compared: the subject
forbids it, so my_printf never sets it.

The section on the subject's rules reads `ci/functions.json`, written by `make functions` on
the compiled libraries. Both files are generated, not committed: the CI makes them in the run
that builds the site, and the page shows a verified state only when their commit is the one it
was built from.

The module is built from the bonus sources (`bonus/src/extension.c` in place of
`src/extension.c`), so the page can show `%b` and `%S`; it writes into memory through
my_snprintf's path where `libmy.a` calls `write(2)`. In free mode the reference is musl, the C
library of Emscripten: where musl lacks a feature (`%b`, `wN`, unknown conversions) the page
says it is no reference, and where it is known to print otherwise it calls the difference
expected.

Arguments are written in the module's memory the way clang lays out a variadic call for
wasm32 (4 byte slots, 8 byte alignment for 64 and 128 bit values), and both functions read
them with `va_arg`. Nothing leaves the tab: the page makes no request after loading.
