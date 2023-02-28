# Tests

| Folder | Content |
|---|---|
| `unit/` | Criterion unit tests: parser, output path, exact decimals, every conversion, and one behaviour per test across them (`test_guarantees.c`) |
| `golden/` | The hard cases (`cases.json`), what glibc printed for each (`glibc.json`), and the harnesses that compare and record |
| `compare/` | my_printf and glibc side by side in one process: every flag combination (`matrix.c`) and random formats (`fuzz.c`) |
| `glibc.Dockerfile` | The reference environment: Debian trixie for x86-64, glibc 2.41, pinned by digest and by archive snapshot |

All the suites compare with glibc itself, so they run on Linux x86-64. Elsewhere, `make
docker_tests` builds the reference image and runs `make check` inside it. The unit tests are
linked with `libmy.a`, as the subject's `unit_tests` rule asks; the suites against glibc build
the bonus sources, for my_snprintf and my_dprintf.

## Golden cases

`cases.json` holds 261 cases in 17 topics. Each one has a format, typed arguments written as C
source (`INT_MIN`, `0x1p-1074`, `"text"`, `null`), and optionally a buffer size for snprintf.
`generate.py` turns them into C calls with the right types.

- `make reference` runs every case through glibc's snprintf, printf (stdout into a pipe) and
  dprintf, and writes `glibc.json`: the stored bytes, the return value, errno, the values stored
  by `%n`, and the length and hash of what reached the descriptor. The exact value of each
  argument is recorded too, for the web playground.
- `make golden` runs the same calls through my_snprintf, my_printf and my_dprintf and requires
  the bytes, the return values and the `%n` values to be identical. errno is not compared: the
  subject forbids the C library, errno included, so my_printf never sets it.
- `make native COMMIT=<sha>` runs the cases marked `native` (those WebAssembly cannot run: 64
  bit `long` and pointers, the x87 `long double`), fails if one differs from glibc, and writes
  my_printf's results with the commit and a description of the machine to `native.json`. The
  web page shows them in place of a live run.

The CI records `glibc.json` again in the pinned image and fails if it differs from the
committed file: the reference shipped with the site is what glibc 2.41 prints.

## Comparison in one process

`make matrix` formats 884,736 combinations with both libraries: the 32 sets of the flags
`-+ #0`, 15 widths and precisions (literal, `*` positive, negative and zero), every conversion
and length modifier, on extreme values (`INT_MIN`, `ULLONG_MAX`, `DBL_TRUE_MIN`, `LDBL_MAX`,
`-0.0`, `inf`, `nan`...).

`make fuzz` generates random formats from a seed (`SEED=7 RUNS=500000 make fuzz`): flags in any
order and number, widths, precisions, length modifiers, unknown and unfinished specifications,
text around them, and sequences of several specifications. A failing case prints its format and
both outputs, and the same seed replays it.

## Sanitizers and Valgrind

`make sanitize` builds the golden, matrix and fuzz suites with AddressSanitizer and UBSan, where
any invalid access or undefined behaviour aborts the run. `make valgrind` runs the golden suite
under Memcheck, leaks included. Both leave out the two cases that write 2^31 bytes, which the
plain golden run covers.

## The subject's rules

`make functions` (`ci/check-functions.sh`) builds `libmy.a` and `bonus/libmy.a` with their
Makefiles, checks that each rule the subject names does what it says, lists the functions the
archives import, and fails on any name outside `subject/allowed-functions.txt` or on `va_copy`
in the sources. It writes `ci/functions.json` for the site. Symbols that the compiler or the
linker add (`_GLOBAL_OFFSET_TABLE_`, `__stack_chk_fail`...) are listed apart.

## What is not compared

- `%m` (strerror, a GNU extension) and POSIX positional arguments (`%1$d`) are not implemented:
  my_printf prints them back as unknown conversions.
- The C locale only: no thousands grouping, a `.` decimal point, ASCII wide characters.
