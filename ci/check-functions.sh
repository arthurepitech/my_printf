#!/bin/sh
# Checks the subject's rules on the delivered libraries: the Makefile rules
# it asks for (libmy.a, all, clean, fclean, re) do what they say; the
# functions libmy.a and bonus/libmy.a import (undefined symbols that no
# other member of the archive defines) are all authorized; va_copy, a macro
# nm cannot see, appears nowhere in the sources outside comments. Fails on
# any violation and writes ci/functions.json for the web page.
# Usage: sh ci/check-functions.sh   (COMMIT=<sha> to name the commit)
# CI runs it in the reference image (tests/glibc.Dockerfile), which names
# itself in REFERENCE_IMAGE: the libraries are then what the Makefiles build
# with Debian's gcc, without the fortify or stack protector defaults of other
# distributions. Nothing from the environment changes the Makefiles' flags.
set -eu
cd "$(dirname "$0")/.."
unset CC CFLAGS CPPFLAGS LDFLAGS COVERAGE MAKEFLAGS MFLAGS MAKEFILES
allowed=$(grep -v '^#' subject/allowed-functions.txt)
# Added by the compiler or the C start-up code, never called by the sources.
startup="__stack_chk_fail __stack_chk_guard __libc_start_main __cxa_finalize
__gmon_start__ _ITM_deregisterTMCloneTable _ITM_registerTMCloneTable
_GLOBAL_OFFSET_TABLE_"
out=ci/functions.json
status=0

json() {
    printf '"%s"' "$(printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g')"
}

imports() {
    nm -u "$1" | awk '$1 == "U" || $1 == "w" { print $2 }' | sort -u > ci/undefined.txt
    nm -g --defined-only "$1" | awk 'NF == 3 { print $3 }' | sort -u > ci/defined.txt
    comm -23 ci/undefined.txt ci/defined.txt
    rm -f ci/undefined.txt ci/defined.txt
}

is_in() {
    printf '%s\n' "$2" | tr ' ' '\n' | grep -qx "$1"
}

library() {
    name=$1
    first=1
    printf '    {"name": %s, "imports": [' "$(json "$name")"
    for symbol in $(imports "$name"); do
        if is_in "$symbol" "$startup"; then
            continue
        fi
        verdict=authorized
        if ! is_in "$symbol" "$allowed"; then
            verdict=forbidden
            status=1
            echo "FORBIDDEN $name imports $symbol" >&2
        fi
        [ $first -eq 1 ] || printf ', '
        first=0
        printf '{"name": %s, "verdict": "%s"}' "$(json "$symbol")" "$verdict"
    done
    printf '], "startup": ['
    first=1
    for symbol in $(imports "$name"); do
        if is_in "$symbol" "$startup"; then
            [ $first -eq 1 ] || printf ', '
            first=0
            json "$symbol"
        fi
    done
    printf ']}'
}

va_copy_places() {
    for file in src/*.c bonus/src/*.c include/*.h bonus/include/*.h; do
        gcc -fpreprocessed -dD -E -P "$file" 2>/dev/null | grep -q 'va_copy' \
            && printf '%s\n' "$file"
    done
    return 0
}

# Each rule must leave the files it promises, and only those.
rule() {
    if [ "$2" -eq 0 ]; then
        printf '"%s": true' "$1"
    else
        echo "BROKEN Makefile rule $1" >&2
        printf '"%s": false' "$1"
    fi
}

check_rules() {
    make -s fclean >/dev/null
    make -s libmy.a >/dev/null && [ -f libmy.a ]; rule libmy.a $?
    printf ', '
    make -s clean >/dev/null && [ -f libmy.a ] && ! ls src/*.o >/dev/null 2>&1; rule clean $?
    printf ', '
    make -s fclean >/dev/null && [ ! -f libmy.a ]; rule fclean $?
    printf ', '
    make -s all >/dev/null && [ -f libmy.a ]; rule all $?
    printf ', '
    make -s re >/dev/null && [ -f libmy.a ] && ls src/*.o >/dev/null 2>&1; rule re $?
    printf ', '
    make -s -C bonus re >/dev/null && [ -f bonus/libmy.a ]; rule bonus/re $?
}

rules=$(check_rules)
case "$rules" in
    *false*) status=1 ;;
esac
places=$(va_copy_places)
if [ -n "$places" ]; then
    status=1
    echo "FORBIDDEN va_copy in: $places" >&2
fi
os=$(uname -s)
if [ -r /etc/os-release ]; then
    # shellcheck disable=SC1091
    os=$(. /etc/os-release && echo "$PRETTY_NAME")
fi
{
    printf '{\n  "commit": %s,\n' "$(json "${COMMIT:-unknown}")"
    printf '  "runner": {"os": %s, "image": %s, "compiler": %s, "arch": %s},\n' \
        "$(json "$os")" "$(json "${REFERENCE_IMAGE:-}")" \
        "$(json "$(cc --version | head -n 1)")" "$(json "$(uname -m)")"
    printf '  "allowed": ['
    printf '%s\n' "$allowed" | sed 's/.*/"&"/' | paste -sd, - | sed 's/,/, /g' | tr -d '\n'
    printf '],\n  "libraries": [\n'
    library libmy.a
    printf ',\n'
    library bonus/libmy.a
    printf '\n  ],\n  "va_copy": ['
    printf '%s\n' "$places" | sed '/^$/d; s/.*/"&"/' | paste -sd, - | tr -d '\n'
    printf '],\n  "makefile": {%s},\n' "$rules"
    printf '  "compliant": %s\n}\n' "$([ $status -eq 0 ] && echo true || echo false)"
} > "$out.tmp"
mv "$out.tmp" "$out"
echo "functions: $(grep -o '"verdict"' "$out" | wc -l | tr -d ' ') imports checked, $([ $status -eq 0 ] && echo 'all authorized' || echo 'some forbidden'), va_copy $([ -n "$places" ] && echo found || echo absent)"
exit $status
