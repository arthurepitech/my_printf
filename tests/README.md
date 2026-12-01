# Tests

| Folder | Content |
|---|---|
| `unit/` | Criterion unit tests: parser, output path, exact decimals, every conversion, one test per bug of the 2023 version |
| `golden/` | The hard cases (`cases.json`), what glibc printed for each (`glibc.json`), and the harnesses that compare and record |
| `compare/` | my_printf and glibc side by side in one process: every flag combination (`matrix.c`) and random formats (`fuzz.c`) |
| `glibc.Dockerfile` | The reference environment: Debian trixie for x86-64, glibc 2.41, pinned by digest and by archive snapshot |

All the suites compare with glibc itself, so they run on Linux x86-64. Elsewhere, `make
docker_tests` builds the reference image and runs `make tests_run` inside it.

## Golden cases

`cases.json` holds 255 cases in 17 topics. Each one has a format, typed arguments written as C
source (`INT_MIN`, `0x1p-1074`, `"text"`, `null`), and optionally a buffer size for snprintf.
`generate.py` turns them into C calls with the right types.

- `make reference` runs every case through glibc's snprintf, printf (stdout into a pipe) and
  dprintf, and writes `glibc.json`: the stored bytes, the return value, errno, the values stored
  by `%n`, and the length and hash of what reached the descriptor. The exact value of each
  argument is recorded too, for the web playground.
- `make golden` runs the same calls through my_snprintf, my_printf and my_dprintf and requires
  all of it to be identical.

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

## What is not compared

- `%m` (strerror, a GNU extension) and POSIX positional arguments (`%1$d`) are not implemented:
  my_printf prints them back as unknown conversions.
- The C locale only: no thousands grouping, a `.` decimal point, ASCII wide characters.
