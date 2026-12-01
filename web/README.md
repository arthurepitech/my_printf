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
| `wasm/` | The C entry points of the module: my_vsnprintf and the C library's vsnprintf on one argument buffer |
| `src/core/` | Format parser, plain language explanations, argument layout in linear memory, case library, musl notes |
| `src/ui/` | Case library, free mode, format breakdown; DOM built with `textContent` only |
| `src/styles/` | One mobile first stylesheet: tokens (colours, type scale, spacing), breakpoints at 600, 900 and 1100 px |
| `tests/` | `unit/`, `integration/` (the WebAssembly build against glibc's results), `e2e/` (Playwright, desktop and mobile, no horizontal scroll at 360 px) |

The case library reads `tests/golden/cases.json` and `tests/golden/glibc.json`, which the
continuous integration records with glibc 2.41 on x86-64. Cases whose arguments do not exist
in wasm32 (64 bit `long`, `size_t` or pointers, the x87 layout of `%La`) are marked and only
checked natively.

Arguments are written in the module's memory the way clang lays out a variadic call for
wasm32 (4 byte slots, 8 byte alignment for 64 and 128 bit values), and both functions read
them with `va_arg`. Nothing leaves the tab: the page makes no request after loading.
