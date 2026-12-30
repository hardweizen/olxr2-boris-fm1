#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Puts the functions of ram_functions.txt into the RAM (fm1.toml ir_pass, called for each unit: IN.ll OUT.ll [UNIT]).

RAM and flash are too far apart for a direct call. Every call from one to the other goes through a pointer instead, that the
compiler reads anew each time. Static functions called by one in the RAM go there too, so that they can still be inlined."""
import re
import sys
from pathlib import Path

src, dst, unit = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3] if len(sys.argv) > 3 else None
text = src.read_text()
if unit is None:                                  # fm1-base's own unit
    dst.write_text(text)
    sys.exit()
lines = text.split("\n")
LISTED = {n for n in (Path(__file__).parent / "ram_functions.txt").read_text().split("\n") if n and n[0] != "#"}
ATTRIBUTES = re.compile(r"\b(?:zeroext|signext|inreg|noalias|nocapture|nonnull|readonly|readnone|returned|writeonly|sret|byval|"
                        r"align \d+|dereferenceable\(\d+\))\s*")
NAME = r'@([\w.$]+|"[^"]+")'
HEAD = re.compile(r"^(define|declare) (.*?)" + NAME + r"\(")


def arguments(s, start):
    """the text between the parenthesis at start and its partner, and the place behind"""
    depth = 0
    for i in range(start, len(s)):
        if s[i] in "([{<":
            depth += 1
        elif s[i] in ")]}>":
            depth -= 1
            if not depth:
                return s[start + 1:i], i + 1
    raise ValueError(s)


def split(s):
    out, depth, last = [], 0, 0
    for i, c in enumerate(s):
        depth += (c in "([{<") - (c in ")]}>")
        if c == "," and not depth:
            out.append(s[last:i].strip())
            last = i + 1
    return out + [s[last:].strip()] if s.strip() else []


def type_of(argument):
    return re.sub(r"\s+%[\w.]+$", "", ATTRIBUTES.sub("", argument)).strip()


types, internal, bodies, name = {}, set(), {}, None
for n, line in enumerate(lines):
    m = HEAD.match(line)
    if m:
        args, end = arguments(line, m.end() - 1)
        result = ATTRIBUTES.sub("", re.sub(r"\b(?:internal|dso_local|hidden|weak|linkonce_odr|available_externally|fastcc)\b\s*", "", m[2])).strip()
        types[m[3]] = f"{result} ({', '.join(type_of(a) for a in split(args))})"
        if m[1] == "define":
            name, bodies[m[3]] = m[3], n
            if " internal " in f" {m[2]}":
                internal.add(m[3])

CALL = re.compile(r"^(\s+(?:%[\w.]+ = )?(?:tail |notail )?call )(.*?)" + NAME + r"\(")
# a function declared without its arguments: call void bitcast (void (...)* @f to void ()*)()
CAST = re.compile(r"^(\s+(?:%[\w.]+ = )?(?:tail |notail )?call )(.*?)bitcast \((.*?)\* " + NAME + r" to (.*?\*)\)\(")
calls, casts, name = {}, {}, None
for n, line in enumerate(lines):
    m = HEAD.match(line)
    if m and m[1] == "define":
        name = m[3]
    elif line == "}":
        name = None
    elif name and (m := CAST.match(line)):
        casts[n] = (name, m)
    elif name and (m := CALL.match(line)):
        calls[n] = (name, m)

ram = LISTED & set(bodies)
while True:
    more = {m[3] for f, m in calls.values() if f in ram and m[3] in internal} - ram
    if not more:
        break
    ram |= more
is_ram = lambda f: f in ram or (f not in bodies and f in LISTED)

far, number = set(), 0
for n, (f, m) in calls.items():
    g, line = m[3], lines[n]
    if g.startswith("llvm.mem") and f in ram:
        args, end = arguments(line, m.end() - 1)
        a = split(args)
        if a[2].split()[-1].isdigit() and int(a[2].split()[-1]) <= 32:
            continue                                                  # done without a call
        kind = g.split(".")[1]
        number += 1
        g2, value = kind, a[1]
        types.setdefault("memset", "i8* (i8*, i32, i32)")
        types.setdefault("memcpy", "i8* (i8*, i8*, i32)")
        if kind not in ("memset", "memcpy"):
            sys.exit(f"ram_code: {f} calls {g}")
        before = ""
        if kind == "memset":
            before, value = f"  %far.v{number} = zext {a[1]} to i32\n", f"i32 %far.v{number}"
        far.add(g2)
        lines[n] = (before + f"  %far.p{number} = load volatile {types[g2]}*, {types[g2]}** @far.{g2}\n"
                    f"  %far.r{number} = call i8* %far.p{number}(i8* {a[0].split()[-1]}, {value if kind == 'memset' else 'i8* ' + a[1].split()[-1]}, {a[2]})")
        if "getelementptr" in a[0] or "bitcast" in a[0] or (kind == "memcpy" and ("getelementptr" in a[1] or "bitcast" in a[1])):
            first = re.sub(r"\balign \d+\s*", "", ATTRIBUTES.sub("", a[0]))
            second = value if kind == "memset" else ATTRIBUTES.sub("", a[1])
            lines[n] = (
                before + f"  %far.p{number} = load volatile {types[g2]}*, {types[g2]}** @far.{g2}\n"
                f"  %far.r{number} = call i8* %far.p{number}({first}, {second}, {a[2]})")
        continue
    if g.startswith("llvm.") or is_ram(f) == is_ram(g):
        continue
    if "..." in types[g]:
        sys.exit(f"ram_code: {f} in the RAM calls {g} with a variable number of arguments")
    number += 1
    far.add(g)
    lines[n] = (f"  %far.p{number} = load volatile {types[g]}*, {types[g]}** @far.{g}\n"
                + m[1] + m[2] + f"%far.p{number}(" + line[m.end():])

for n, (f, m) in casts.items():
    g = m[4]
    if is_ram(f) == is_ram(g):
        continue
    number += 1
    far.add(g)
    types.setdefault(g, m[3])
    lines[n] = (f"  %far.p{number} = load volatile {types[g]}*, {types[g]}** @far.{g}\n"
                f"  %far.c{number} = bitcast {types[g]}* %far.p{number} to {m[5]}\n"
                + m[1] + m[2] + f"%far.c{number}(" + lines[n][m.end():])

for f in ram:
    line = lines[bodies[f]]
    m = re.match(r"^(.*\)(?: (?:local_)?unnamed_addr)?(?: #\d+)?)(.*\{)$", line)
    if not m or " section " in line:
        sys.exit(f"ram_code: what is this: {line}")
    lines[bodies[f]] = f'{m[1]} section ".c1_text.{f}"{m[2]}'
if far:
    first = next(i for i, line in enumerate(lines) if HEAD.match(line))
    new = [f"@far.{g} = internal global {types[g]}* @{g}, align 4" for g in sorted(far)]
    new += [f"declare i8* @{g}({'i8*, i32, i32' if g == 'memset' else 'i8*, i8*, i32'})" for g in ("memset", "memcpy")
            if g in far and not any(HEAD.match(line) and HEAD.match(line)[3] == g for line in lines)]
    lines[first:first] = new
dst.write_text("\n".join(lines))
