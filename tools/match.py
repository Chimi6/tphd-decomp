"""Names the HD game's functions by comparing them with the reference decomp, compiled by tools/refbuild.py.

Writes build/matches.csv: address,size,file,name,score. No agent and no guessing by hand: a pair is kept only when
strings, constants, calls, shape and neighbours agree better than any other pair does.
"""
import bisect
import collections
import csv
import json
import math
import multiprocessing
import os
import struct

import refbuild
from objfile import Obj
from rpx import ROOT, R_ADDR16_LO, Rpx

BUILD = os.path.join(ROOT, "build")


def shape(code):
    """what a function's instructions say regardless of compiler: constants compared, loaded, tested; counts by kind"""
    imm, kinds = collections.Counter(), collections.Counter()
    for (w,) in struct.iter_unpack(">I", code):
        op = w >> 26
        if op in (10, 11):
            v = w & 0xFFFF
            if v > 1:
                imm["c", v] += 1
            kinds["cmp"] += 1
        elif op == 14 and not w >> 16 & 31:
            v = w & 0xFFFF
            if v > 1:
                imm["l", v] += 1
        elif op == 16:
            kinds["bc"] += 1
        elif op in (59, 63):
            kinds["fp"] += 1
        elif 32 <= op <= 55 and op not in (46, 47):
            v, base = w & 0xFFFF, w >> 16 & 31
            kinds["store" if op & 4 else "load"] += 1
            if base > 2 and 16 < v < 0x7000:  # a member: both compilers use the same layout
                imm["o", v] += 1
        elif w == 0x4E800421 or w == 0x4E800420:
            kinds["icall"] += 1
    return imm, kinds


class Func:
    __slots__ = ("refs", "key", "size", "calls", "texts", "floats", "imm", "kinds", "file", "order")


def common(a, b):
    n = sum((a & b).values())
    m = sum((a | b).values())
    return n, m


def score(r, h, bound, idf):
    """log-odds that reference function r is HD function h"""
    ratio = math.log((h.size + 24) / (r.size + 24))
    s = 1.2 - 5.0 * ratio * ratio
    for a, b, gain, loss in ((r.texts, h.texts, 5.0, 1.6), (r.floats, h.floats, 2.2, 1.2), (r.imm, h.imm, 1.3, 0.5)):
        if a or b:
            for k in (a & b):
                s += gain * min(a[k], b[k], 2) * idf.get(k, 1.0)
            miss = sum((a - b).values()) + sum((b - a).values())
            s -= loss * math.log1p(miss)
    for k in ("bc", "fp", "load", "store", "icall"):
        x, y = r.kinds[k], h.kinds[k]
        s -= 0.35 * abs(x - y) / math.sqrt(x + y + 1)
    a = bound.get(r.key)
    if a is not None and a != h.key:
        s -= 4
    x, y = sum(r.calls.values()), sum(h.calls.values())
    s -= 0.5 * abs(x - y) / math.sqrt(x + y + 1)
    known = 0
    for name, n in r.calls.items():
        a = bound.get(name)
        if a is not None:
            known += 1
            s += 1.6 if a in h.calls else -0.9
    return s


def load_hd(rpx):
    funcs = json.load(open(os.path.join(BUILD, "functions.json")))
    starts = [a for a, _ in funcs]
    index = {a: i for i, a in enumerate(starts)}
    rodata = [rpx.by_name[".rodata"], rpx.by_name[".data"]]
    out = []
    for i, (a, n) in enumerate(funcs):
        f = Func()
        f.key, f.size, f.order, f.file = a, n, i, None
        f.calls, f.texts, f.floats = collections.Counter(), collections.Counter(), collections.Counter()
        code = rpx.text.data[a - rpx.text.addr:a - rpx.text.addr + n]
        f.imm, f.kinds = shape(code)
        f.refs = set()
        for k, (w,) in enumerate(struct.iter_unpack(">I", code)):
            if w >> 26 == 18 and w & 0x03FFFFFC:
                d = w & 0x03FFFFFC
                d -= (d & 0x02000000) << 1
                t = a + 4 * k + d
                if w & 1 or not a <= t < a + n:
                    f.calls[t] += 1
        out.append(f)
    for at, t, g, _ in rpx.relocations(".text"):
        if t != R_ADDR16_LO:
            continue
        f = out[bisect.bisect_right(starts, at) - 1]
        f.refs.add(g)
        op = rpx.text.data[(at & ~3) - rpx.text.addr] >> 2
        for s in rodata:
            o = g - s.addr
            if 0 <= o < s.size:
                constant(f, s.data, o, op)
    return out, index


def constant(f, data, o, op):
    if op in (48, 50):
        n = 4 if op == 48 else 8
        v = struct.unpack_from(">f" if n == 4 else ">d", data, o)[0]
        if v == v and abs(v) < 1e30 and v not in (0.0, 1.0):
            f.floats["f", float(f"{v:.6g}")] += 1
        return
    end = data.find(b"\0", o)
    if 4 <= end - o < 400:
        text = data[o:end]
        if all(c >= 32 or c in (9, 10) for c in text):
            f.texts["t", text] += 1


def load_ref(path):
    o = Obj(path)
    out = []
    for name, sec, value, size, _bind in o.functions():
        f = Func()
        f.key, f.size, f.order, f.file = name, size, len(out), None
        f.calls, f.texts, f.floats = collections.Counter(), collections.Counter(), collections.Counter()
        f.imm, f.kinds = shape(o.data[sec][value:value + size])
        f.refs = set()
        for off, t, sym, add in o.relocs.get(sec, ()):
            if not value <= off < value + size:
                continue
            n, s, v, _, kind, _ = o.symbols[sym]
            if t in (10, 18):
                f.calls[n if kind != 3 else f"{o.names[s]}+{add}"] += 1
            if t == R_ADDR16_LO and kind != 3 and kind != 2 and not n.startswith("."):
                f.refs.add((n, add))
            if t == R_ADDR16_LO and 0 < s < 0xFF00 and o.data[s] and o.flags[s] & 4 == 0:
                op = o.data[sec][off & ~3] >> 2
                if v + add < len(o.data[s]):
                    constant(f, o.data[s], v + add, op)
        out.append(f)
    return out


SHARED = {}


def align(p):
    """best increasing alignment of a file's functions with its window: they keep the order of the source"""
    fs, (lo, hi) = SHARED["ref"][p], SHARED["window"][p]
    cand, bound, idf, out = SHARED["hd"][lo:hi], SHARED["bound"], SHARED["idf"], {}
    grid = [[score(r, h, bound, idf) if h.size < 2.6 * r.size + 40 and r.size < 2.6 * h.size + 40 else -9.0 for h in cand]
            for r in fs]
    n, m = len(fs), len(cand)
    best = [[0.0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        row, below, g = best[i], best[i + 1], grid[i]
        for j in range(m - 1, -1, -1):
            x, y, z = below[j], row[j + 1], below[j + 1] + g[j] - 0.4
            x = x if x > y else y
            row[j] = x if x > z else z
    i = j = 0
    while i < n and j < m:
        if best[i][j] == best[i + 1][j]:
            i += 1
        elif best[i][j] == best[i][j + 1]:
            j += 1
        else:
            others = max([grid[i][k] for k in range(max(0, j - 12), min(m, j + 13)) if k != j], default=-9)
            out[p, fs[i].key] = (cand[j].key, grid[i][j], grid[i][j] - others)
            i += 1
            j += 1
    return out


def globals_of(ref, hd, index, result):
    """data symbols: the HD address that turns up in the same functions, and only there"""
    pair, left, right, own = collections.Counter(), collections.Counter(), collections.Counter(), {}
    seen = {}
    for p, fs in ref.items():
        for r in fs:
            q = result.get((p, r.key))
            if not q or q[1] < 2.5 or r.key in seen:
                continue
            seen[r.key] = 1
            h = hd[index[q[0]]]
            for x in {n for n, _ in r.refs}:
                left[x] += 1
                own.setdefault(x, set()).add(p)
            base = collections.defaultdict(set)
            for n, add in r.refs:
                base[n].add(add)
            for y in h.refs:
                right[y] += 1
            for n, adds in base.items():
                for y in h.refs:
                    for add in adds:
                        pair[n, y - add] += 1 / len(adds)
    best = {}
    for (n, y), c in pair.items():
        both = c / (left[n] + max(right[y], c) - c)
        if c >= 1.9 or left[n] == 1:
            best.setdefault(n, []).append((both, c, y))
    out, used = [], set()
    ranked = sorted(((max(v), sorted(v)[-2][0] if len(v) > 1 else 0, n) for n, v in best.items()), reverse=True)
    for (both, c, y), second, n in ranked:
        if c >= 2 and both > 0.35 and both > second * 1.15 and y not in used:
            used.add(y)
            out.append((None, n, y))
    return out


def main():
    version = str(refbuild.VERSION)
    rpx = Rpx()
    hd, index = load_hd(rpx)
    placed = json.load(open(os.path.join(BUILD, "files.json")))
    first, last = {}, {}
    for a, (p, _) in placed.items():
        i = index[int(a)]
        first[p], last[p] = min(first.get(p, i), i), max(last.get(p, i), i)
    base = os.path.join(BUILD, "ref", version)
    files = [os.path.relpath(os.path.join(d, n), base)[:-2] for d, _, ns in os.walk(base) for n in ns if n.endswith(".o")]
    # files are linked in alphabetical order inside a folder: an unplaced one lies between its placed neighbours
    folders = collections.defaultdict(list)
    for p in files:
        folders[os.path.dirname(p)].append(p)
    window = {}
    for folder, ps in folders.items():
        ps.sort(key=lambda p: os.path.basename(p).lower())
        known = [p for p in ps if p in first]
        good = []
        for p in known:  # keep a rising chain
            while good and first[good[-1]] > first[p]:
                good.pop()
            good.append(p)
        pos = {p: k for k, p in enumerate(ps)}
        for p in ps:
            before = [q for q in good if pos[q] < pos[p]]
            after = [q for q in good if pos[q] > pos[p]]
            if p in good or (before and after):
                lo = last[before[-1]] + 1 if before else max(0, first[p] - 200)
                hi = first[after[0]] if after else min(len(hd), last[p] + 200)
                if hi - lo < 1500:
                    window[p] = (lo, hi)
    ref = {p: load_ref(os.path.join(base, p + ".o")) for p in window}
    count = collections.Counter(k for f in hd for c in (f.texts, f.floats, f.imm) for k in c)
    idf = {k: min(1.0, max(0.12, 1 - math.log(n) / 8)) for k, n in count.items()}
    print(f"{len(ref)} of {len(files)} reference files have a window, {sum(map(len, ref.values()))} functions")
    byname = {r.key: r for fs in ref.values() for r in fs}
    proved = {}
    if os.path.exists(os.path.join(BUILD, "proved.json")):  # from the last tools/check.py --all
        proved = {n: int(a, 16) for n, a in json.load(open(os.path.join(BUILD, "proved.json"))).items()}
    bound, result = dict(proved), {}
    for turn in range(5):
        result, votes = {}, collections.defaultdict(collections.Counter)
        SHARED.update(hd=hd, ref=ref, window=window, bound=bound, idf=idf)
        with multiprocessing.get_context("fork").Pool(10) as pool:
            for part in pool.imap_unordered(align, sorted(ref, key=lambda p: -len(ref[p])), chunksize=2):
                result.update(part)
        # a callee's name: the calls of matched pairs, in the same number and order of kinds, vote for it
        taken = {}
        for (p, name), (a, s, gap) in result.items():
            if s > 3 and gap > 0.5 and (name not in taken or taken[name][1] < s):
                taken[name] = (a, s)
        for p, fs in ref.items():
            for r in fs:
                q = result.get((p, r.key))
                if q and q[1] > 3:
                    h = hd[index[q[0]]]
                    if len(r.calls) and abs(len(r.calls) - len(h.calls)) <= 1:
                        for x, y in zip(r.calls, h.calls):
                            votes[x][y] += 1
        bound = {n: a for n, (a, _) in taken.items() if n not in proved} | proved
        owner = {a: 1e9 for a in bound.values()}
        ranked = sorted(((v.most_common(1)[0][1], sum(v.values()), v.most_common(1)[0][0], n) for n, v in votes.items()), reverse=True)
        for n, rest, a, name in ranked:
            if n < 3 or n / rest <= 0.6 or name in taken or a in owner:
                continue
            r, h = byname.get(name), hd[index[a]] if a in index else None
            if h is None or (r and score(r, h, bound, idf) < -0.5) or (not r and name.startswith("_ZN") and n < 6):
                continue
            bound[name], owner[a] = a, n
        sure = sum(1 for a, s, g in result.values() if s > 3)
        print(f"turn {turn + 1}: {len(result)} paired, {sure} strong, {len(bound)} names known")
    rows = [(f"{a:08X}", hd[index[a]].size, p, n, f"{s:.1f}", f"{g:.1f}") for (p, n), (a, s, g) in result.items()]
    rows.sort()
    with open(os.path.join(BUILD, "matches.csv"), "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(("address", "size", "file", "name", "score", "gap"))
        w.writerows(rows)
    data = globals_of(ref, hd, index, result)
    json.dump(data, open(os.path.join(BUILD, "data.json"), "w"), indent=0)
    print(f"{len(data)} data symbols found")
    json.dump({n: f"{a:08X}" for n, a in sorted(bound.items())}, open(os.path.join(BUILD, "bound.json"), "w"), indent=0)
    code = sum(f.size for f in hd)
    print(f"strong pairs cover {sum(r[1] for r in rows if float(r[4]) > 3) / code:.1%} of the code")


if __name__ == "__main__":
    main()
