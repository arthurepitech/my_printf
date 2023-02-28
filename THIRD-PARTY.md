# Third-party software

The web demo ships code written by others. This list is generated from the bundle and
`web/package-lock.json` by `web/scripts/third-party.ts`: the build fails when a component,
a licence or an upstream changes, and `npm run third-party` in `web/` rewrites it. The exact
versions of the npm packages are in `web/package-lock.json` and, with the licence texts, on
the site's "Third-party software" page (`web/third-party.html`).

## Components not from npm

| Component | Version | Licence | Upstream | On the page |
| --- | --- | --- | --- | --- |
| Emscripten runtime | 7.0.1 | MIT | https://github.com/emscripten-core/emscripten | The JavaScript glue of my_printf's WebAssembly module, and Emscripten's system code compiled into it |
| musl libc | 1.2.6 | MIT | https://musl.libc.org | The C library compiled into the WebAssembly, as modified by Emscripten 7.0.1: vsnprintf, the reference of free mode |
| dlmalloc | 2.8.6 | CC0-1.0 | https://gee.cs.oswego.edu/dl/html/malloc.html | The memory allocator compiled into the WebAssembly by Emscripten 7.0.1 |

## npm packages bundled into the page

| Component | Licence | Upstream | On the page |
| --- | --- | --- | --- |
| @fontsource-variable/inter | OFL-1.1 | https://github.com/fontsource/font-files | Font files and their CSS |
| @fontsource/jetbrains-mono | OFL-1.1 | https://github.com/fontsource/font-files | Font files and their CSS |
| rolldown | MIT | https://github.com/rolldown/rolldown | Code bundled into the page's JavaScript |
| vite | MIT | https://github.com/vitejs/vite | Code bundled into the page's JavaScript |
