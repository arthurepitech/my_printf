# my_printf

A reimplementation of the C printf family in C11 that takes nothing from the C library but
`write(2)` and `errno`. It prints exactly what glibc prints, byte for byte, return value and
errno included. The same code runs in the browser, compiled to WebAssembly, next to glibc's own
results: **[printf.adsdevelopment.site](https://printf.adsdevelopment.site)**.

## What it does

- `my_printf`, `my_dprintf` and `my_snprintf`, and their `va_list` forms `my_vprintf`,
  `my_vdprintf` and `my_vsnprintf`.
- Conversions `%d %i %u %o %x %X %b %B %c %s %p %n %% %f %F %e %E %g %G %a %A`, wide
  characters with `%lc %ls %C %S`.
- Flags `- + space # 0 ' I`, widths and precisions written or taken from `*`, and the length
  modifiers `hh h l ll L q j z Z t` with the C23 `wN` and `wfN`.
- Floating point through the exact decimal value of the number, rounded half to even: `%.1f`
  of 0.35 is `0.3`, `%.0f` of 2.5 is `2`. `double` and `long double` (80 bit x87, 128 bit).
- glibc's answers where the standard leaves room: `(nil)`, `(null)`, unknown conversions
  printed back, the second parser glibc switches to, and its quirks.
- Errors like glibc: `-1` with `EOVERFLOW` past `INT_MAX` bytes, `EINVAL` for an unfinished
  specification, `EILSEQ` for a wide character outside ASCII, the `errno` of a failed write.

Not implemented: `%m` (a GNU extension) and POSIX positional arguments (`%1$d`). The C locale
only.

## Build and run

Requirements: a C11 compiler and `make`. The tests need Linux on x86-64, or Docker.

```bash
make            # builds libmy.a
make tests_run  # every suite, against the glibc of the machine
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
web/   the playground: TypeScript around the WebAssembly build (see web/README.md)
```

The state of a call lives on its stack: no allocation, no global variable. Every byte goes
through `output_bytes`, which counts it, so the return value cannot drift from the output.

## Tests

```bash
make unit        # 74 Criterion unit tests, one per bug of the 2023 version among them
make golden      # 261 cases through my_snprintf, my_printf and my_dprintf, against glibc 2.41
make matrix      # 884,736 flag, width and precision combinations, side by side with glibc
make fuzz        # 200,000 random formats from a seed (SEED=, RUNS=)
make sanitize    # golden, matrix and 50,000 formats under AddressSanitizer and UBSan
make valgrind    # the golden cases under Memcheck
make docker_tests  # all of it in the pinned reference image, from any machine
```

- **Golden cases** (`tests/golden/cases.json`): integers at their limits, every length
  modifier, bases and prefixes, `*` widths, flag conflicts, text and wide text, pointers and
  `%n`, exact rounding, `%e %g %a`, long double, unknown specifications, overflow and errors.
  glibc's results are recorded in `tests/golden/glibc.json`; the CI records them again and
  fails if they differ.
- **Reference environment**: Debian trixie for x86-64 with glibc 2.41, pinned by digest and by
  a snapshot of the archive (`tests/glibc.Dockerfile`).
- **Web**: the WebAssembly build passes the same golden cases (all those that do not need a 64
  bit `long` or pointer), plus unit tests and Playwright tests on desktop and mobile.

Details: [tests/README.md](tests/README.md).

## Deployment

Each push to `main` that passes every check publishes the playground as a signed image holding
only its files (`web/site.Dockerfile`), with a build provenance attestation. The server
installs it after checking that the signature comes from this repository's workflow on `main`.

## About

Epitech project (first year, 2022), written alone. Revised in 2026: rewritten around one
parser and one output path, every conversion of glibc's printf, exact floating point, tests
against glibc itself, and the web playground.
