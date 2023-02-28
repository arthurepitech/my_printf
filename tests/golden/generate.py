"""Turns tests/golden/cases.json into C: one call per case, with typed arguments.

Usage: generate.py CASES.json REFERENCE.json|- OUTPUT.c

With a reference (the glibc results recorded by record.c), the expected
results are embedded too, for golden.c. With "-", only the calls are
generated, for record.c itself.
"""

from __future__ import annotations

import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any

# C type of each argument kind, and the golden_arg_t field holding its value.
TYPES: dict[str, tuple[str, str]] = {
    "int": ("int", "i"),
    "char": ("int", "i"),
    "unsigned": ("unsigned int", "u"),
    "long": ("long", "i"),
    "unsigned long": ("unsigned long", "u"),
    "long long": ("long long", "i"),
    "unsigned long long": ("unsigned long long", "u"),
    "intmax_t": ("intmax_t", "i"),
    "uintmax_t": ("uintmax_t", "u"),
    "size_t": ("size_t", "u"),
    "ptrdiff_t": ("ptrdiff_t", "i"),
    "int_fast32_t": ("int_fast32_t", "i"),
    "wint_t": ("wint_t", "u"),
    "double": ("double", "d"),
    "long double": ("long double", "ld"),
    "pointer": ("void *", "u"),
    "string": ("char *", "s"),
    "bytes": ("char *", "s"),
    "wstring": ("wchar_t *", "w"),
}
COUNT_TYPES = {"int", "signed char", "short", "long", "long long"}
DEFAULT_BUFFER = 4096


@dataclass
class Case:
    key: str
    index: int
    data: dict[str, Any]


def c_string(text: str) -> str:
    """A C string literal: octal escapes for anything outside printable ASCII."""
    out = []
    for byte in text.encode("latin-1"):
        char = chr(byte)
        if char in '"\\?':
            out.append("\\" + char)
        elif 32 <= byte < 127:
            out.append(char)
        else:
            out.append(f"\\{byte:03o}")
    return '"' + "".join(out) + '"'


def c_bytes(values: list[int]) -> str:
    return "{" + ", ".join(str(v) for v in values) + "}" if values else "{0}"


def load_cases(path: Path) -> list[Case]:
    document = json.loads(path.read_text(encoding="utf-8"))
    cases: list[Case] = []
    seen: set[str] = set()
    for group in document["groups"]:
        for case in group["cases"]:
            key = f"{group['id']}/{case['id']}"
            if key in seen:
                raise SystemExit(f"duplicate case {key}")
            seen.add(key)
            cases.append(Case(key, len(cases), case))
    return cases


def argument_storage(case: Case) -> list[str]:
    """Static arrays for strings and %n targets: their address is constant."""
    lines = []
    for k, (kind, value) in enumerate(case.data["args"]):
        name = f"case_{case.index}_{k}"
        if kind == "string" and value is not None:
            lines.append(f"static char {name}[] = {c_string(value)};")
        elif kind == "bytes":
            data = list(bytes.fromhex(value))
            lines.append(f"static char {name}[{len(data)}] = {c_bytes(data)};")
        elif kind == "wstring" and value is not None:
            points = [ord(c) for c in value] + [0]
            lines.append(f"static wchar_t {name}[] = {c_bytes(points)};")
        elif kind == "count":
            if value not in COUNT_TYPES:
                raise SystemExit(f"{case.key}: unknown count type {value}")
            lines.append(f"static {value} {name};")
    return lines


def argument_initializer(case: Case, k: int, kind: str, value: Any) -> str:
    name = f"case_{case.index}_{k}"
    if kind == "count":
        return f'{{.type = "count", .target = &{name}, .size = sizeof({name})}}'
    if kind not in TYPES:
        raise SystemExit(f"{case.key}: unknown argument type {kind}")
    c_type, field = TYPES[kind]
    if field in ("s", "w"):
        pointer = "NULL" if value is None else name
        return f'{{.type = "{kind}", .{field} = {pointer}}}'
    casts = {
        "i": "long long",
        "u": "unsigned long long",
        "d": "double",
        "ld": "long double",
    }
    expression = f"({c_type})({value})" if field in ("i", "u") else f"({value})"
    if kind == "pointer":
        expression = f"(uintptr_t)({value})"
    return f'{{.type = "{kind}", .{field} = ({casts[field]}){expression}}}'


def call_arguments(case: Case) -> str:
    parts = []
    for k, (kind, _) in enumerate(case.data["args"]):
        if kind == "count":
            parts.append(f"({case.data['args'][k][1]} *)a[{k}].target")
            continue
        c_type, field = TYPES[kind]
        if kind == "pointer":
            parts.append(f"(void *)(uintptr_t)a[{k}].u")
        elif field in ("i", "u"):
            parts.append(f"({c_type})a[{k}].{field}")
        else:
            parts.append(f"a[{k}].{field}")
    return "".join(", " + part for part in parts)


def case_code(case: Case) -> list[str]:
    args = case.data["args"]
    lines = argument_storage(case)
    initializers = [
        argument_initializer(case, k, kind, value)
        for k, (kind, value) in enumerate(args)
    ]
    if not initializers:
        initializers = ['{.type = "none"}']
    lines.append(f"static golden_arg_t args_{case.index}[] = {{")
    lines.extend(f"    {item}," for item in initializers)
    lines.append("};")
    fmt = c_string(case.data["format"])
    rest = call_arguments(case)
    lines += [
        f"static int run_{case.index}(int api, char *buffer, size_t size)",
        "{",
        f"    golden_arg_t *a = args_{case.index};",
        "",
        "    (void)a;",
        "    if (api == API_SNPRINTF)",
        f"        return SNPRINTF(buffer, size, {fmt}{rest});",
        "    if (api == API_PRINTF)",
        f"        return PRINTF({fmt}{rest});",
        f"    return DPRINTF(1, {fmt}{rest});",
        "}",
        "",
    ]
    return lines


def expected_code(case: Case, reference: dict[str, Any]) -> list[str]:
    if case.key not in reference:
        raise SystemExit(f"{case.key}: missing from the reference, run make reference")
    result = reference[case.key]
    stored = list(result["snprintf"]["output"].encode("latin-1"))
    counts = result["snprintf"]["counts"] or [0]
    lines = [f"static const char expected_{case.index}[] = {c_bytes(stored)};"]
    lines.append(f"static const long long counts_{case.index}[] = {c_bytes(counts)};")
    return lines


def api_result(result: dict[str, Any]) -> str:
    errno = result["errno"] or "0"
    return f"{{{result['returned']}, {errno}, {result['length']}ULL, 0x{result['hash']}ULL}}"


def table_entry(case: Case, reference: dict[str, Any] | None) -> str:
    data = case.data
    fields = [
        f'.key = "{case.key}"',
        f".format = {c_string(data['format'])}",
        f".run = run_{case.index}",
        f".args = args_{case.index}",
        f".arg_count = {len(data['args'])}",
        f".buffer = {data.get('buffer', DEFAULT_BUFFER)}",
        f".huge = {'true' if data.get('huge', False) else 'false'}",
        f".native = {'true' if 'native' in data else 'false'}",
    ]
    if reference is not None:
        result = reference[case.key]
        snp = result["snprintf"]
        fields += [
            f".returned = {snp['returned']}",
            f".error = {snp['errno'] or '0'}",
            f".stored = expected_{case.index}",
            f".stored_length = {len(snp['output'].encode('latin-1'))}",
            f".counts = counts_{case.index}",
            f".count_count = {len(snp['counts'])}",
            f".printed = {api_result(result['printf'])}",
            f".descriptor = {api_result(result['dprintf'])}",
        ]
    return "{" + ", ".join(fields) + "},"


def generate(cases: list[Case], reference: dict[str, Any] | None) -> str:
    lines = [
        "/* Generated by tests/golden/generate.py from cases.json: do not edit. */",
        "",
    ]
    for case in cases:
        lines += case_code(case)
        if reference is not None:
            lines += expected_code(case, reference)
            lines.append("")
    lines.append("static const golden_case_t CASES[] = {")
    lines += [f"    {table_entry(case, reference)}" for case in cases]
    lines += ["};", "", f"#define CASE_COUNT {len(cases)}", ""]
    return "\n".join(lines)


def main(argv: list[str]) -> int:
    if len(argv) != 4:
        print(__doc__, file=sys.stderr)
        return 2
    cases = load_cases(Path(argv[1]))
    reference = None
    if argv[2] != "-":
        reference = json.loads(Path(argv[2]).read_text(encoding="utf-8"))["cases"]
    Path(argv[3]).write_text(generate(cases, reference), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
