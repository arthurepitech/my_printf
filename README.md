# my_printf

A reimplementation of printf in C11, for Epitech's my_printf subject: the library takes
nothing from the C library but `write(2)`. It prints exactly what glibc prints, byte for byte,
return value included. The same code runs in the browser, compiled to WebAssembly, next to
glibc's own results: **[printf.adsdevelopment.site](https://printf.adsdevelopment.site)**.

## The subject's rules

[The subject](https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-1/B-CPE-101/My_Printf/my_printf/my_printf.pdf)
(B-CPE-101, edition 1.2) asks for a library `libmy.a` holding `my_printf`, prototyped like
printf and following C99 with all its flags, and says: "The whole libC is forbidden, except
va_start, va_end, va_arg, malloc, free and write."

- No `va_copy`, no `memset` or `memcpy` (even the calls a compiler emits for a struct copy or a
  loop of zeros), no `errno`: it belongs to the C library too. On an error my_printf returns
  `-1`, like glibc, and leaves errno alone, where glibc sets it.
- The Makefile lists every C file, with the rules `libmy.a`, `all`, `clean`, `fclean`, `re`,
  `unit_tests` and `tests_run`.
- `%b` and `%S` are bonuses, in `bonus/` with its own Makefile.

`make functions` checks all of it on the compiled libraries: it runs each Makefile rule, lists
the functions `libmy.a` and `bonus/libmy.a` import (`nm -u`, minus what the archive defines),
fails on anything but the six authorized names, and looks for `va_copy` in the sources, which
`nm` cannot see. The list is in `subject/allowed-functions.txt`; the result goes to
`ci/functions.json`, which the CI embeds in the site it builds in the same run. Today both
libraries import `write` and nothing else.

## What it does

- `my_printf` in `libmy.a`, the core: conversions `%d %i %u %o %x %X %c %s %p %n %% %f %F %e
  %E %g %G %a %A`, and wide characters with `%lc %ls`.
- The bonus, `bonus/libmy.a`: the same core plus `%b %B` (binary, as in C23 and glibc 2.35) and
  `%S %C`, plus `my_dprintf` and `my_snprintf`. `%S` and `%C` follow glibc's meaning, `%ls` and
  `%lc`, and not the subject's `%S`, which prints non printable characters in octal: that way
  they can be compared with glibc. There are no `va_list` forms (`my_vprintf`...): handing a
  `va_list` received as an argument on to the engine needs `va_copy`.
- Flags `- + space # 0 ' I`, widths and precisions written or taken from `*`, and the length
  modifiers `hh h l ll L q j z Z t` with the C23 `wN` and `wfN`.
- Floating point through the exact decimal value of the number, rounded half to even: `%.1f`
  of 0.35 is `0.3`, `%.0f` of 2.5 is `2`. `double` and `long double` (80 bit x87, 128 bit).
- glibc's answers where the standard leaves room: `(nil)`, `(null)`, unknown conversions
  printed back, the second parser glibc switches to, and its quirks.
- Errors where glibc has them: `-1` past `INT_MAX` bytes, for an unfinished specification, a
  wide character outside ASCII or a failed write, without errno.

Not implemented: `%m` (a GNU extension) and POSIX positional arguments (`%1$d`). The C locale
only.

## Build and run

Requirements: a C11 compiler and `make`. The tests need Linux on x86-64, or Docker.

```bash
make              # builds libmy.a
make -C bonus     # builds bonus/libmy.a
make tests_run    # the unit tests, linked with libmy.a
make check        # every suite, against the glibc of the machine
```

```c
#include "my_printf.h"

int main(void)
{
    my_printf("%-8s|%+.3e|%#x\n", "printf", 12345.678, 255);
    return 0;
}
```

```bash
cc main.c -Iinclude -L. -lmy
```

## Architecture

```
src/   spec_parse, spec_length  flags, width, precision, one length modifier, the conversion
       engine                   copies the text, dispatches, models glibc's two parsers
       args                     reads each argument with the exact type its modifier names
       conv_integer, conv_text  d i u o x X b B, c s %, sign, prefix, precision and padding
       conv_wide, conv_pointer  lc ls in the C locale, p and n
       conv_float, float_emit   f e g from the exact expansion; inf and nan
       conv_hex_float           a A, laid out as glibc does for each format
       bigdec                   the exact decimal value of m * 2^e, in base 10^9, half to even
       output, output_end       the only way out: buffer, count, short writes, errors
       extension                the core's conversions beyond C99: none
bonus/ src/extension.c          %b %B %S %C, in place of src/extension.c
       src/my_snprintf.c        my_snprintf and my_dprintf, the other ways out
       Makefile                 bonus/libmy.a from the core sources and these two
web/   the playground: TypeScript around the WebAssembly build (see web/README.md)
```

The state of a call lives on its stack: no allocation, no global variable. Every byte goes
through `output_bytes`, which counts it, so the return value cannot drift from the output.

## Tests

```bash
make tests_run   # 74 Criterion unit tests, one per bug of the 2023 version among them
make -C bonus tests_run  # the bonus conversions and functions
make functions   # the subject's rules, on the compiled libraries
make golden      # 261 cases through my_snprintf, my_printf and my_dprintf, against glibc 2.41
make matrix      # 884,736 flag, width and precision combinations, side by side with glibc
make fuzz        # 200,000 random formats from a seed (SEED=, RUNS=)
make sanitize    # golden, matrix and 50,000 formats under AddressSanitizer and UBSan
make valgrind    # the golden cases under Memcheck
make native      # my_printf's results on this machine for the cases WebAssembly cannot run
make check       # all of the above
make docker_tests  # all of it in the pinned reference image, from any machine
```

The suites against glibc link the bonus build, for my_snprintf and my_dprintf. They compare the
bytes, the return value and the values stored by `%n`; errno is not compared, since the
subject forbids it.

- **Golden cases** (`tests/golden/cases.json`): integers at their limits, every length
  modifier, bases and prefixes, `*` widths, flag conflicts, text and wide text, pointers and
  `%n`, exact rounding, `%e %g %a`, long double, unknown specifications, overflow and errors.
  glibc's results are recorded in `tests/golden/glibc.json`; the CI records them again and
  fails if they differ.
- **Reference environment**: Debian trixie for x86-64 with glibc 2.41, pinned by digest and by
  a snapshot of the archive (`tests/glibc.Dockerfile`).
- **Web**: the WebAssembly build passes the same golden cases (all those that do not need a 64
  bit `long` or pointer, or the x87 `long double`), plus unit tests and Playwright tests on
  desktop and mobile. For the others, the page shows my_printf's x86-64 results recorded by
  `make native` in the same CI run.

Details: [tests/README.md](tests/README.md).

## Third-party software

The page ships Emscripten's runtime with part of musl and dlmalloc in the WebAssembly module,
two typefaces and the bundler's helpers: [THIRD-PARTY.md](THIRD-PARTY.md), and the page's
footer, list them with their licences. The npm part is generated from the lockfile.

## Deployment

Each push to `main` that passes every check publishes the playground as a signed image holding
only its files (`web/site.Dockerfile`), with a build provenance attestation. The server
installs it after checking that the signature comes from this repository's workflow on `main`.

## About

Epitech project (first year, 2022), written alone. Revised in 2026: rewritten around one
parser and one output path, every conversion of glibc's printf within the subject's rules,
exact floating point, tests against glibc itself, and the web playground.
