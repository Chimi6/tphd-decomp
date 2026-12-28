"""Which functions of the original are copies of a verified one: tools/copies.py [--test] [--groups N]

The original's compiler put inline functions and templates into every source file that used them, ours merges them.
Read by tools/record.py; the rule is in docs/verification.md. --test plants mistakes, --groups lists what has no verified twin.
"""
import argparse
import bisect
import collections
import csv
import json
import os
import pickle
import random
import re
import struct

import starts
from rpx import R_ADDR16_HA, R_ADDR16_HI, R_ADDR16_LO, ROOT, Rpx

TYPE_INFO, SHARED_WORDS, WRITABLE = 0x100D1258, 0x1012E000, 0x100D3B00
SHORT = 6  # instructions: record.py's limit for functions that are too small to tell apart


class Code:
    def __init__(self):
        self.rpx = Rpx()
        self.size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
        self.text = self.rpx.text
        self.address = {}  # instruction -> (kind, the address it is a half of)
        for at, kind, to, _ in self.rpx.relocations(".text"):
            if kind in (R_ADDR16_LO, R_ADDR16_HI, R_ADDR16_HA):
                self.address[at & ~3] = kind, to
        self.pointers = {at: to for s in (".rodata", ".data") for at, _, to, _ in self.rpx.relocations(s)}
        self.sorted_pointers = sorted(self.pointers)
        self.sure, self.never = set(), set()
        self.records = {}
        self.changed = {}  # planted mistakes: instruction -> (word, address)

    def words(self, at):
        o = at - self.text.addr
        out = list(struct.unpack_from(f">{self.size[at] // 4}I", self.text.data, o))
        for x, (w, _) in self.changed.items():
            if at <= x < at + self.size[at]:
                out[(x - at) // 4] = w
        return out

    def target(self, x):
        return self.changed[x][1] if x in self.changed else self.address.get(x)

    def shape(self, at):
        """what copies have in common: the code without the numbers that may differ"""
        out = []
        for i, w in enumerate(self.words(at)):
            if at + 4 * i in self.address:
                w &= 0xFFFF0000
            elif w >> 26 == 18:
                to = jump(at + 4 * i, w)
                w = w & 0xFC000003 | (to - at if at <= to < at + self.size[at] else 0x1000000)
            out.append(w)
        return tuple(out)

    def constant(self, a, b, n):
        """n bytes that nobody can write, with no address among them"""
        if max(a, b) + n > WRITABLE or min(a, b) < 0x10000000:
            return False
        p, q = self.rpx.bytes_at(a, n), self.rpx.bytes_at(b, n)
        return p is not None and len(p) == n and p == q and not self.points(a, n) and not self.points(b, n)

    def points(self, a, n):
        i = bisect.bisect_left(self.sorted_pointers, a - 3)
        return i < len(self.sorted_pointers) and self.sorted_pointers[i] < a + n

    def string(self, a):
        raw = self.rpx.bytes_at(a, 400) if 0x10000000 <= a < WRITABLE else None
        text = raw.split(b"\0")[0] if raw else b""
        return text if 3 < len(text) < 400 and all(32 <= c < 127 or c in (9, 10) for c in text) else None

    def tables(self, a, b, pairs):
        """two tables of the same class, entry by entry the same function or a copy"""
        if (a | b) & 3 or max(a, b) >= WRITABLE or min(a, b) < 0x10000000:
            return False
        read = lambda x: self.pointers[x] if x in self.pointers else struct.unpack(">I", self.rpx.bytes_at(x, 4) or b"\0" * 4)[0]
        p, q = read(a + 4), read(b + 4)
        if not p or not q or read(a) != read(b) or read(p) != TYPE_INFO or read(q) != TYPE_INFO or read(p + 8) < SHARED_WORDS or read(p + 8) != read(q + 8):
            return False
        n, m = read(p + 4), read(q + 4)
        if not self.string(n) or self.string(n) != self.string(m):
            return False
        for k in range(8, 0x800, 8):
            f, g = read(a + k + 4), read(b + k + 4)
            if (f in self.size) != (g in self.size):
                return False
            if f not in self.size:
                return k > 8
            if read(a + k) != read(b + k) or not self.same(f, g, pairs):
                return False
        return False

    def same(self, a, b, pairs):
        """pairs: what is taken as equal while it is being looked at, for functions that call each other"""
        if a == b or (a, b) in pairs or not self.changed and (a, b) in self.sure:
            return True
        if not self.changed and (a, b) in self.never or self.size.get(a, 0) != self.size.get(b, 1):
            return False
        pairs.add((a, b))
        x, y = self.words(a), self.words(b)
        for i, (v, w) in enumerate(zip(x, y)):
            p, q = self.target(a + 4 * i), self.target(b + 4 * i)
            if (p is None) != (q is None):
                return False
            if p:
                op = v >> 26
                if p[0] != q[0] or v >> 16 != w >> 16:
                    return False
                if p[1] == q[1]:
                    continue
                if p[0] != R_ADDR16_LO:
                    continue  # the upper half: the lower one that goes with it has the whole address, see halves()
                if op in (32, 34, 40, 42, 48, 50):  # a constant is read: as many bytes as the instruction reads
                    if not self.constant(p[1], q[1], {34: 1, 40: 2, 42: 2, 50: 8}.get(op, 4)):
                        return False
                elif op != 14 or not (self.string(p[1]) is not None and self.string(p[1]) == self.string(q[1]) or self.tables(p[1], q[1], pairs)):
                    return False
            elif v >> 26 == 18 and w >> 26 == 18:
                if (v ^ w) & 3:
                    return False
                to, other = jump(a + 4 * i, v), jump(b + 4 * i, w)
                inside = a <= to < a + self.size[a]
                if inside != (b <= other < b + self.size[b]) or (to - a != other - b if inside else not self.same(to, other, pairs)):
                    return False
            elif v != w:
                return False
        return self.halves(a, x) and self.halves(b, y)

    def halves(self, at, words):
        """each upper half of an address belongs to a lower half in the same function that was compared"""
        low = {t[1] for i in range(len(words)) if (t := self.target(at + 4 * i)) and t[0] == R_ADDR16_LO}
        return all(t[1] in low for i in range(len(words)) if (t := self.target(at + 4 * i)) and t[0] != R_ADDR16_LO)

    def destroys(self, a):
        """the global objects a destructor is registered for: the records are zero, the object, the destructor"""
        if not self.records:
            for at, to in self.pointers.items():
                if at >= WRITABLE and to in self.size and at - 4 in self.pointers and at - 8 not in self.pointers and self.rpx.bytes_at(at - 8, 4) == bytes(4):
                    self.records.setdefault(to, set()).add(self.pointers[at - 4])
        return self.records.get(a, set())

    def copy(self, a, b):
        pairs = set()
        if self.same(a, b, pairs):
            if not self.changed:
                self.sure |= pairs
            return True
        if not self.changed:
            self.never.add((a, b))
        return False


def jump(at, w):
    return (0 if w & 2 else at) + ((w & 0x3FFFFFC) ^ 0x2000000) - 0x2000000


def in_headers():
    """names of functions that every file that uses them may have: weak ones, in our objects and the reference's"""
    from objfile import Obj
    out, strong = set(), set()
    store = os.path.join(ROOT, "build", "weak.pickle")
    old = pickle.load(open(store, "rb")) if os.path.exists(store) else {}
    new = {}
    for top in ("check", "ref"):
        for d, _, names in os.walk(os.path.join(ROOT, "build", top), followlinks=True):
            for n in names:
                p = os.path.join(d, n)
                if n.endswith(".o"):
                    stamp = os.path.getmtime(p)
                    if old.get(p, (0,))[0] != stamp:
                        s = [(x[0], x[5]) for x in Obj(p).symbols if x[4] == 2 and 0 < x[1] < 0xFF00]
                        old[p] = stamp, [n for n, b in s if b == 2], [n for n, b in s if b != 2]
                    new[p] = old[p]
                    out.update(new[p][1])
                    strong.update(new[p][2])
    pickle.dump(new, open(store, "wb"))
    return out - strong


def plain(n):
    return re.sub(r"([CD])1E", r"\g<1>2E", n)


def find(code, rows):
    """rows: address -> (file, name, state), as in config/progress.csv. Returns {copy: (file, name, what it is a copy of)} and what was left out"""
    inline = in_headers()
    twins = collections.defaultdict(list)
    done = {int(a, 16): r for a, r in rows.items()}
    for a, (_, n, state) in sorted(done.items()):
        if state == "verified" and a in code.size:
            twins[code.shape(a)].append(a)
    table = starts.table(code.rpx, code.size)
    segment = collections.defaultdict(collections.Counter)
    for a, (f, n, state) in done.items():
        if state == "verified" and not n.endswith(".part"):
            segment[bisect.bisect_left(table, a)][f] += 1
    out, left = {}, collections.defaultdict(list)
    for a, z in code.size.items():
        if a in done:
            continue
        equal = [b for b in twins.get(code.shape(a), ()) if code.copy(a, b)]
        if not equal:
            continue
        names = {plain(done[b][1]) for b in equal}
        near = segment[bisect.bisect_left(table, a)].most_common(2)
        if z // 4 < SHORT:
            left["too short"].append((a, equal[0]))
        elif len(names) > 1:
            left["several names"].append((a, equal[0]))
        elif not names <= inline:
            left["not from a header"].append((a, equal[0]))
        elif code.destroys(a) != code.destroys(equal[0]):  # equal code, but for an object of another class
            left["another object"].append((a, equal[0]))
        elif not near or len(near) > 1 and near[0][1] < 4 * near[1][1]:
            left["no file"].append((a, equal[0]))
        else:
            out[a] = near[0][0], done[equal[0]][1], equal[0]
    return out, left


def test(code, pairs, count=300):
    """one word of a copy is changed: it must not be a copy any more"""
    dice, passed, kinds = random.Random(1), [], collections.Counter()
    for a in dice.sample(sorted(pairs), min(count, len(pairs))):
        words, places = code.words(a), collections.defaultdict(list)
        for i, w in enumerate(words):
            x = a + 4 * i
            if x in code.address:
                if code.address[x][0] == R_ADDR16_LO:
                    places["address"].append(x)
            elif w >> 26 == 18:
                places["call target"].append(x)
            elif w >> 26 in (7, 8, 10, 11, 12, 13, 14, 15, 24, 25, 28):
                places["constant"].append(x)
            elif w >> 26 >= 32 and w >> 26 < 56:
                places["offset"].append(x)
        if not places:
            continue
        kind = dice.choice(sorted(places))
        x = dice.choice(places[kind])
        w, to = words[(x - a) // 4], code.address.get(x)
        if kind == "address":
            to = to[0], to[1] + dice.choice((-8, -4, 4, 8))
        elif kind == "call target":
            w = w & 0xFC000003 | (dice.choice(sorted(code.size)) - x) & 0x3FFFFFC
        else:
            w ^= 4 << dice.randrange(12)
        code.changed = {x: (w, to)}
        kinds[kind] += 1
        if code.copy(a, pairs[a]):
            passed.append((f"{a:08X}", f"{x:08X}", kind))
        code.changed = {}
    print(f"{sum(kinds.values())} mistakes {dict(kinds)}, not noticed: {len(passed)} {passed[:5]}")


def groups(code, rows, found, count):
    """functions nobody has named, equal to each other but to no verified one, the most bytes first"""
    by = collections.defaultdict(list)
    for a in code.size:
        if f"{a:08X}" not in rows and a not in found:
            by[code.shape(a)].append(a)
    out = []
    for v in by.values():
        while v:
            same = [a for a in v if code.copy(a, v[0])]
            v[:] = [a for a in v if a not in same]
            if len(same) > 1:
                out.append(same)
    out.sort(key=lambda g: -len(g) * code.size[g[0]])
    print(f"{len(out)} groups, {sum(map(len, out))} functions, {sum(len(g) * code.size[g[0]] for g in out)} bytes")
    for g in out[:count]:
        print(f"{g[0]:08X} {len(g)} x {code.size[g[0]]}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--test", action="store_true")
    ap.add_argument("--groups", type=int, default=0)
    a = ap.parse_args()
    code = Code()
    with open(os.path.join(ROOT, "config", "progress.csv")) as f:
        rows = {r["address"]: (r["file"], r["name"], r["state"]) for r in csv.DictReader(f) if r["state"] != "copy"}
    found, left = find(code, rows)
    print(f"copies: {len(found)}, {sum(code.size[x] for x in found)} bytes; left out:",
          {k: (len(v), sum(code.size[x] for x, _ in v)) for k, v in left.items()})
    if a.test:
        test(code, {x: b for x, (_, _, b) in found.items()})
        test(code, dict(p for k, v in left.items() if k != "too short" for p in v))  # equal too, and of more kinds
    if a.groups:
        groups(code, rows, found, a.groups)


if __name__ == "__main__":
    main()
