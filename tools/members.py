"""Members HD added or removed: how the member offsets of a class shift against the reference.

  tools/members.py [class ...]      without a class: every class that seems to differ
  tools/members.py -g <global variable> <its address> <its length>

A member is recognised by which functions use it and how wide it is read, on both sides. The two lists of
offsets are then lined up in order, as members keep their order.
"""
import collections
import csv
import json
import os
import re
import struct
import sys

from objfile import Obj
from rpx import ROOT, Rpx

WIDTH = {32: 4, 33: 4, 36: 4, 37: 4, 34: 1, 35: 1, 38: 1, 39: 1, 40: 2, 41: 2, 42: 2, 43: 2, 44: 2, 45: 2,
         48: "f", 49: "f", 52: "f", 53: "f", 14: "a"}


def offsets(code, relocated=()):
    """(offset, width) of everything that is used relative to a register that does not hold a global's address"""
    out, high = set(), {1, 13, 2}
    for i, (w,) in enumerate(struct.iter_unpack(">I", code)):
        op, d, a, v = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xFFFF
        if op == 15 and a == 0:
            high.add(d)
            continue
        if op in WIDTH and a and a not in high and 4 * i not in relocated and 8 <= v < 0x8000:
            out.add((v, WIDTH[op]))
        if op in (32, 34, 40, 42, 14, 12, 13) and d not in (1, 2, 13):
            high.discard(d)
        if op == 31 and w >> 1 & 0x3FF in (444, 266) and not {d, a} & {1, 2, 13}:
            high.discard(a if w >> 1 & 0x3FF == 444 else d)
    return out


def of(name):
    m = re.match(r"_ZNK?(\d+)", name)
    return name[m.end():m.end() + int(m[1])] if m else None


def align(x, y):
    """x, y: [(offset, {(function, width)})] in order -> [(offset, offset, weight)]"""
    n, m = len(x), len(y)
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    like = {}
    where = collections.defaultdict(set)
    for j, (_, f) in enumerate(y):
        for k in f:
            where[k].add(j)
    for i, (_, f) in enumerate(x):
        c = collections.Counter(j for k in f for j in where[k])
        for j, k in c.items():
            s = k * k / len(f | y[j][1])
            if s >= 0.5:
                like[i, j] = s
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1], like.get((i, j), 0) and like[i, j] + best[i + 1][j + 1])
    i = j = 0
    out = []
    while i < n and j < m:
        if (i, j) in like and best[i][j] == like[i, j] + best[i + 1][j + 1]:
            out.append((x[i][0], y[j][0], like[i, j]))
            i, j = i + 1, j + 1
        elif best[i][j] == best[i + 1][j]:
            i += 1
        else:
            j += 1
    return out


OBJS = {}


def pairs(rows, rpx, size):
    """the offsets of a class lined up; rows: its functions in build/matches.csv"""
    ours, theirs = collections.defaultdict(set), collections.defaultdict(set)
    for r in rows:
        p = os.path.join(ROOT, "build", "check", r["file"] + ".o")
        if not os.path.exists(p):
            continue
        if p not in OBJS:
            if len(OBJS) > 50:
                OBJS.clear()
            o = Obj(p)
            OBJS[p] = o, {n: (s, v, z) for n, s, v, z, _ in o.functions()}
        o, functions = OBJS[p]
        if r["name"] not in functions:
            continue
        s, v, z = functions[r["name"]]
        moved = {x[0] // 4 * 4 - v for x in o.relocs.get(s, ()) if v <= x[0] < v + z}
        a = int(r["address"], 16)
        for k, w in offsets(o.data[s][v:v + z], moved):
            ours[k].add((r["name"], w))
        for k, w in offsets(rpx.bytes_at(a, size[a])):
            theirs[k].add((r["name"], w))
    return align(sorted(ours.items()), sorted(theirs.items()))


def inside(code, base, length, relocs=None):
    """(offset, width) of what is used of one global variable; relocs: {offset in the code: offset in the variable}"""
    out, reg = set(), {}
    for i, (w,) in enumerate(struct.iter_unpack(">I", code)):
        op, d, a, v = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xFFFF
        s = v - 0x10000 if v & 0x8000 else v
        at = None
        if relocs is not None and (4 * i in relocs or 4 * i + 2 in relocs):
            x = relocs.get(4 * i, relocs.get(4 * i + 2))
            if op == 15:
                reg.pop(d, None)
                continue
            at = base + x
        elif op == 15 and a == 0:
            reg[d] = v << 16
            continue
        elif a in reg and op in WIDTH:
            at = reg[a] + s
        if op in WIDTH and at is not None and base <= at < base + length:
            if op != 14 or relocs is None or at != base:
                out.add((at - base, WIDTH[op]))
        if op in (14, 13):
            if at is not None:
                reg[d] = at
            else:
                reg.pop(d, None)
        elif op in (32, 34, 40, 42, 12, 7, 8, 15):
            reg.pop(d, None)
        elif op == 31 and w >> 1 & 0x3FF == 444:
            if d in reg and d == w >> 11 & 31:
                reg[a] = reg[d]
            else:
                reg.pop(a, None)
        elif op in (20, 21, 23, 24, 25, 26, 27, 28, 29):
            reg.pop(a, None)
        elif op == 31:
            reg.pop(d, None)
            if w >> 1 & 0x3FF in (28, 60, 412, 316, 476, 124, 284, 24, 536, 792, 824, 26, 922, 954):
                reg.pop(a, None)
        elif op == 18 and w & 1:
            for k in (0, *range(3, 13)):
                reg.pop(k, None)
    return out


def variable(name, base, length, rpx, size):
    """the same for a global variable, over all matched functions"""
    ours, theirs = collections.defaultdict(set), collections.defaultdict(set)
    rows = collections.defaultdict(list)
    for r in csv.DictReader(open(os.path.join(ROOT, "build", "matches.csv"))):
        if float(r["score"]) >= 2:
            rows[r["file"]].append(r)
    for f, l in rows.items():
        p = os.path.join(ROOT, "build", "check", f + ".o")
        if not os.path.exists(p):
            continue
        o = Obj(p)
        functions = {n: (s, v, z) for n, s, v, z, _ in o.functions()}
        for r in l:
            if r["name"] not in functions:
                continue
            s, v, z = functions[r["name"]]
            rel = {x[0] - v: x[3] for x in o.relocs.get(s, ()) if v <= x[0] < v + z and o.symbols[x[2]][0] == name}
            if not rel:
                continue
            a = int(r["address"], 16)
            for k, w in inside(o.data[s][v:v + z], 0x40000000, length, rel):
                ours[k].add((r["name"], w))
            for k, w in inside(rpx.bytes_at(a, size[a]), base, length):
                theirs[k].add((r["name"], w))
    return align(sorted(ours.items()), sorted(theirs.items()))


def show(name, found):
    last = None
    for a, b, s in found:
        if last and last[0] == b - a:
            last[1:] = [last[1] + s, a]
        else:
            if last and last[1] >= 1.5:
                print(f"    {first:X}..{last[2]:X} -> {first + last[0]:X}: {last[0]:+X}, weight {last[1]:.1f}")
            last, first = [b - a, s, a], a
    if last:
        print(f"    {first:X}..{last[2]:X} -> {first + last[0]:X}: {last[0]:+X}, weight {last[1]:.1f}")


def main():
    rpx = Rpx()
    size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
    if len(sys.argv) > 3 and sys.argv[1] == "-g":  # -g <variable> <its address> <its length>
        show(sys.argv[2], variable(sys.argv[2], int(sys.argv[3], 16), int(sys.argv[4], 16), rpx, size))
        return
    classes = collections.defaultdict(list)
    for r in csv.DictReader(open(os.path.join(ROOT, "build", "matches.csv"))):
        c = of(r["name"])
        if c and float(r["score"]) >= 2 and (len(sys.argv) < 2 or c in sys.argv[1:]):
            classes[c].append(r)
    for c, rows in sorted(classes.items()):
        steps, last = [], 0
        for a, b, s in pairs(rows, rpx, size):
            if b - a == last:
                steps[-1:] = [(*steps[-1][:4], steps[-1][4] + s, a)] if steps else []
            else:
                steps.append((a, b, last, b - a, s, a))
                last = b - a
        steps = [x for x in steps if len(sys.argv) > 1 or x[4] >= 3]
        if steps:
            print(f"{c} ({len(rows)} functions)")
            for a, b, was, now, s, end in steps:
                print(f"    {a:X}..{end:X} -> {b:X}: {now:+X} (was {was:+X}), weight {s:.1f}")


if __name__ == "__main__":
    main()
