"""Guesses which source file each function came from. Writes build/files.json: {address: [file, evidence]}.

Evidence "string": the function uses a text that only one source file of the reference decomp (zeldaret/tp) has.
Evidence "between": it lies between two such functions of the same file, with no other file's in between.
The linker keeps a file's functions together, so a file seen in two far places keeps only its densest part.
"""
import bisect
import collections
import json
import os
import re
import sys

from rpx import ROOT, R_ADDR16_LO, Rpx

TP = os.environ.get("TP_DECOMP", os.path.join(ROOT, "..", "tp"))
LITERAL = re.compile(rb'"((?:[^"\\\n]|\\.)*)"')
ESCAPE = {b"n": b"\n", b"t": b"\t", b'"': b'"', b"\\": b"\\"}
FAR = 0x18000


def literals():
    """text -> source files that contain it"""
    found = collections.defaultdict(set)
    for top in ("src", "libs", "include"):
        for d, _, names in os.walk(os.path.join(TP, top)):
            for n in names:
                if not n.endswith((".cpp", ".c", ".h", ".inc")):
                    continue
                path = os.path.join(d, n)
                for line in open(path, "rb"):
                    if line.lstrip().startswith(b"#include"):
                        continue
                    for m in LITERAL.finditer(line):
                        text = re.sub(rb'\\([nt"\\])', lambda x: ESCAPE[x[1]], m[1])
                        found[text].add(os.path.relpath(path, TP))
    return found


def anchors(rpx, starts, texts):
    data = [rpx.by_name[".rodata"], rpx.by_name[".data"]]
    votes = collections.defaultdict(collections.Counter)
    for a, t, g, _ in rpx.relocations(".text"):
        if t != R_ADDR16_LO:
            continue
        for s in data:
            o = g - s.addr
            if 0 <= o < s.size:
                text = s.data[o:s.data.find(b"\0", o)]
                src = texts.get(text, ()) if len(text) >= 5 else ()
                if len(src) == 1:
                    f = next(iter(src))
                    if f.endswith((".cpp", ".c")):
                        votes[starts[bisect.bisect_right(starts, a) - 1]][f] += 1
    return {a: v.most_common(1)[0][0] for a, v in votes.items() if len(v) == 1}


def main():
    rpx = Rpx()
    funcs = json.load(open(os.path.join(ROOT, "build", "functions.json")))
    starts = [a for a, _ in funcs]
    found = anchors(rpx, starts, literals())
    where = collections.defaultdict(list)
    for a in sorted(found):
        where[found[a]].append(a)
    kept = {}
    for f, at in where.items():
        parts = [[at[0]]]
        for a in at[1:]:
            parts[-1].append(a) if a - parts[-1][-1] < FAR else parts.append([a])
        parts.sort(key=len, reverse=True)
        if len(parts) == 1 or len(parts[0]) > len(parts[1]):
            kept.update((a, f) for a in parts[0])
    out = {a: [f, "string"] for a, f in kept.items()}
    order = sorted(kept)
    for a, b in zip(order, order[1:]):
        if kept[a] == kept[b]:
            for k in range(bisect.bisect_right(starts, a), bisect.bisect_left(starts, b)):
                out[starts[k]] = [kept[a], "between"]
    json.dump(out, open(os.path.join(ROOT, "build", "files.json"), "w"))
    size = dict(funcs)
    print(f"{len(found)} functions with a telling text, {len(kept)} kept, {len(set(kept.values()))} files")
    print(f"{len(out)} functions placed, {sum(size[a] for a in out) / rpx.text.size:.1%} of the code")
    if "-v" in sys.argv:
        last = None
        for a in order:
            if kept[a] != last:
                last = kept[a]
                print(hex(a), last)


if __name__ == "__main__":
    main()
