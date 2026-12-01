# my_printf

A reimplementation of the C standard `printf` function, packaged as a static library.

The goal of the project was to handle variadic arguments and the formatting rules of `printf`
without using the standard library.

## Features

- Conversions: `%d`, `%i`, `%u`, `%o`, `%x`, `%X`, `%b` (binary), `%c`, `%s`, `%S`, `%f`, `%F`,
  `%p`, `%n` and `%%`.
- Flags `#` and `+`, the `l` length modifier, and precision for floating point numbers.

## Build

Requirements: `gcc`, `make`. Tests use [Criterion](https://github.com/Snaipe/Criterion).

```bash
make            # builds libmy.a
make tests_run  # 29 unit tests
```

## Usage

```c
#include "my.h"

int main(void)
{
    my_printf("%s has %d items, %x in hexadecimal\n", "list", 42, 42);
    return 0;
}
```

```bash
gcc main.c -I./include -L. -lmy
```

## About

Epitech project (first year, 2022), written alone.
