"""Checks our functions against the original ones: the same inputs must give the same results, writes and calls.

  tools/check.py [-v] [--runs N] [--only text] <source file> ...
A path that exists in src/ or libs/ here is ours; otherwise the reference's own file is tried as it is.
Names come from config/symbols.csv, then from the matcher (build/matches.csv). See docs/verification.md.
"""
import argparse
import collections
import csv
import json
import multiprocessing
import os
import pickle
import re
import subprocess
import sys

import refbuild
from objfile import Obj
from rpx import ROOT, Rpx

WORK = os.path.join(ROOT, "build", "check")
OURS, UNKNOWN_CODE, UNKNOWN_DATA = 0x03000000, 0x03800000, 0x0C000000  # within reach of a call
HELPERS = 0x02C42EFC, 0x02C43288  # the compiler's routines that save and restore registers
FORMAT = 2  # of the cached units: raise it when compile_unit or Types changes
RUNTIME = {"memcpy", "memset", "memmove", "PSMTXCopy"}  # done by the engine itself: often built into the caller


def names():
    """(name -> address of code, name -> address of data, (file, name) -> address)"""
    code, data, local = {}, {}, {}
    p = os.path.join(ROOT, "build", "bound.json")
    if os.path.exists(p):
        code.update({n: int(a, 16) for n, a in json.load(open(p)).items()})
    p = os.path.join(ROOT, "build", "matches.csv")
    if os.path.exists(p):
        for r in csv.DictReader(open(p)):
            if float(r["score"]) > 1.0:
                local[r["file"], r["name"]] = int(r["address"], 16)
    p = os.path.join(ROOT, "build", "data.json")
    if os.path.exists(p):
        for f, n, a in json.load(open(p)):
            if f:
                local[f, n] = a
            else:
                data[n] = a
    with open(os.path.join(ROOT, "config", "symbols.csv")) as f:
        for r in csv.DictReader(f):
            a = int(r["address"], 16)
            for n in [n for n, x in code.items() if x == a]:  # what we know beats what the matcher voted for
                del code[n]
            if r["file"]:
                local[r["file"], r["name"]] = a
            else:
                (code if 0x02000000 <= a < 0x10000000 else data)[r["name"]] = a
    return code, data, local


def compile_unit(path, extra=()):
    """clang to IR (for the signatures) and to an object"""
    mine = os.path.exists(os.path.join(ROOT, path))
    out = os.path.join(WORK, path)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    cache = f"{out}.{FORMAT}.pickle"
    try:  # compile again only when something it was made from has changed
        stamp = os.path.getmtime(cache)
        used = open(out + ".d").read().replace("\\\n", " ").split(":", 1)[1].split()
        headers = max((os.path.getmtime(d) for t in ("include", "src", "libs") for d, _, _ in os.walk(os.path.join(ROOT, t))), default=0)
        if not extra and stamp > headers and all(os.path.getmtime(os.path.join(refbuild.TP, x)) < stamp for x in
                                 [*used, refbuild.CLANG[0], refbuild.__file__]):
            return out, *pickle.load(open(cache, "rb"))
    except (OSError, IndexError, EOFError, pickle.PickleError):
        pass
    first = [os.path.join(ROOT, i) for i in ("include", "src", "libs/JSystem/include")]
    src = os.path.join(ROOT if mine else refbuild.TP, path)
    r = subprocess.run([*refbuild.CLANG, *refbuild.arguments(path, refbuild.VERSION, first), "-g", "-DTPHD=1", *extra,
                        "-MD", "-MF", out + ".d", "-S", "-emit-llvm", src, "-o", out + ".ll"], cwd=refbuild.TP, capture_output=True, text=True, errors="replace")
    if r.returncode:
        raise SystemExit("does not compile: " + path + "\n" + "\n".join(
            x for x in r.stderr.splitlines() if "error" in x or "note" in x)[:3000])
    subprocess.run([*refbuild.CLANG, "--target=powerpc-unknown-eabi", "-mcpu=750", "-O2", "-ffunction-sections", "-Wno-everything",
                    "-c", out + ".ll", "-o", out + ".o"], check=True)
    made = Obj(out + ".o"), Types(out + ".ll").sigs
    os.remove(out + ".ll")
    pickle.dump(made, open(cache, "wb"))
    return out, *made


class Types:
    """Signatures of everything a unit defines or calls, from its LLVM IR"""

    def __init__(self, path):
        self.meta, self.sigs = {}, {}
        lines = open(path, errors="replace").read().splitlines()
        for x in lines:
            m = re.match(r"^(!\d+) = (?:distinct )?(.*)", x)
            if m:
                self.meta[m[1]] = m[2]
        for x in lines:
            if x.startswith(("define ", "declare ")):
                m = re.search(r'@("[^"]+"|[\w.$]+)\(', x)
                if m and not m[1].startswith("llvm."):
                    self.sigs[m[1].strip('"')] = self.signature(x, m)

    def field(self, node, name):
        m = re.search(rf"\b{name}: (![0-9]+|\d+|\"[^\"]*\"|\w+)", self.meta.get(node, ""))
        return m[1] if m else None

    def size(self, node, depth=0):
        """bytes behind a type, or 0 when it is not known"""
        if not node or depth > 9:
            return 0
        s = self.field(node, "size")
        if s:
            return int(s) // 8
        return self.size(self.field(node, "baseType"), depth + 1)

    def pointee(self, node, depth=0):
        """(bytes, const) of what a pointer type points to; None for other types"""
        text = self.meta.get(node, "")
        if depth > 9 or not text.startswith("!DIDerivedType"):
            return None
        if re.search(r"tag: DW_TAG_(pointer|reference)_type", text):
            to = self.field(node, "baseType")
            return self.size(to), "DW_TAG_const_type" in self.meta.get(to, ""), "DIFlagArtificial" in text
        return self.pointee(self.field(node, "baseType"), depth + 1)

    @staticmethod
    def split(args):
        out, depth, cur = [], 0, ""
        for c in args:
            depth += c in "([{<"
            depth -= c in ")]}>"
            if c == "," and not depth:
                out.append(cur.strip())
                cur = ""
            else:
                cur += c
        return out + [cur.strip()] if cur.strip() else out

    def signature(self, line, m):
        depth, i = 1, m.end()
        while depth:
            depth += line[i] == "("
            depth -= line[i] == ")"
            i += 1
        params = self.split(line[m.end():i - 1])
        dbg = re.search(r"!dbg (!\d+)", line)
        types = []
        if dbg:
            arr = self.field(self.field(dbg[1], "type") or "", "types")
            types = re.findall(r"!\d+|null", self.meta.get(arr, "")[2:]) if arr else []
        kinds, outs, g, f, k = "", [], 0, 0, 1
        for q in params:
            if q == "...":
                continue
            sret = "sret(" in q
            node = None
            if not sret and k < len(types):
                node = types[k]
                k += 1
            if q.startswith("float"):
                kinds, f = kinds + "f", f + 1
            elif q.startswith("double"):
                kinds, f = kinds + "d", f + 1
            elif q.startswith("ptr"):
                if sret:
                    outs.append((g, self.size(types[0]) if types else 12))
                elif node:
                    p = self.pointee(node)
                    if p and 0 < p[0] <= 0x40 and not p[1] and not p[2]:
                        outs.append((g, p[0]))
                    # what the callee only reads (100 + register): const, or a class passed by value
                    size = p[0] if p and p[1] and not p[2] else 0 if p else self.size(node)
                    if 0 < size <= 0x40 and g < 8:
                        outs.append((100 + g, size))
                kinds, g = kinds + "p", g + 1
            elif q.startswith("i64"):
                g += g & 1
                kinds, g = kinds + "l", g + 2
            else:
                t = q.split()[0]
                kinds += {"i1": "b", "i8": "c" if "signext" in q else "C", "i16": "s" if "signext" in q else "S"}.get(t, "i")
                g += 1
        head = line[:m.start()]
        r = re.search(r"\b(void|float|double|ptr|i\d+)\s*$", re.sub(r"(range|dereferenceable|dereferenceable_or_null)\([^)]*\)", "", head).strip())
        r = r[1] if r else "void"
        size = {"i1": 1, "i8": 1, "i16": 2, "i64": 8}.get(r, 4)
        return kinds, "v" if r == "void" else "f" if r in ("float", "double") else "i", size, g, f, outs


class Unit:
    def __init__(self, path, known, extra=()):
        self.path = path
        self.out, self.obj, self.sigs = compile_unit(path, extra)
        self.code, self.data, self.local = known
        self.bind = {}  # learned while checking

    def address(self, name):
        for at in (self.bind.get(name), self.local.get((self.path, name)), self.code.get(name), self.data.get(name)):
            if at:
                return at
        return None

    def link(self):
        o = self.obj
        self.base, at = {}, OURS
        for i, fl in enumerate(o.flags):
            if fl & 2 and o.size[i]:
                at = (at + max(4, o.align[i]) - 1) & -max(4, o.align[i])
                self.base[i] = at
                at += o.size[i]
        self.fake, self.where = {}, {}
        value = []
        for n, s, v, z, kind, _ in o.symbols:
            a = self.address(n) if n else None
            if a and kind != 3:
                value.append(a)
            elif 0 < s < 0xFF00:
                value.append(self.base.get(s, 0) + v)
            elif s == 0xFFF1:
                value.append(v)
            else:
                call = n in self.sigs or n in RUNTIME
                a = (UNKNOWN_CODE + 16 * len(self.fake)) if call else UNKNOWN_DATA + 0x20000 * len(self.fake)
                self.fake[n] = a
                value.append(a)
            if n:
                self.where[n] = value[-1]
        image = bytearray(at - OURS)
        for i, b in self.base.items():
            image[b - OURS:b - OURS + len(o.data[i])] = o.data[i]
        for i, rel in o.relocs.items():
            if i not in self.base:
                continue
            for off, t, sym, add in rel:
                p = self.base[i] + off
                v = value[sym] + add
                q = p - OURS
                if t == 1:
                    image[q:q + 4] = (v & 0xFFFFFFFF).to_bytes(4, "big")
                elif t in (4, 5, 6):
                    v = {4: v, 5: v >> 16, 6: (v + 0x8000) >> 16}[t] & 0xFFFF
                    image[q:q + 2] = v.to_bytes(2, "big")
                elif t in (10, 18):
                    w = int.from_bytes(image[q:q + 4], "big") & 0xFC000003 | (v - p) & 0x03FFFFFC
                    image[q:q + 4] = w.to_bytes(4, "big")
                elif t == 26:
                    image[q:q + 4] = ((v - p) & 0xFFFFFFFF).to_bytes(4, "big")
                else:
                    raise SystemExit(f"relocation type {t} in {self.path}")
        self.image = bytes(image)
        self.mine = {n: (self.base[s] + v, z) for n, s, v, z, _ in o.functions()}

    def job(self, size, only, runs, verbose, builtins):
        lines = [f"runs {runs}", "helper %X %X" % HELPERS] + (["verbose"] if verbose else [])
        for a, c, p in (("02000020", 1, "text"), ("10000000", 1, "rodata"), ("100D3B00", 0, "data")):
            lines.append(f"image {a} {c} {os.path.join(WORK, p + '.bin')}")
        open(self.out + ".img", "wb").write(self.image)
        ro = 1
        lines.append(f"image {OURS:X} {ro} {self.out}.img")
        lines += [f"size {a:X} {n:X}" for a, n in size.items()]
        lines += [f"builtin {a:X} {n}" for n, a in builtins.items()]
        if "PSMTXCopy" in self.code:
            lines.append(f"builtin {self.code['PSMTXCopy']:X} PSMTXCopy")
        for n in RUNTIME:
            if n in self.where:
                lines.append(f"builtin {self.where[n]:X} {n}")
        for n, (kinds, _, _, g, f, outs) in self.sigs.items():
            if n in self.where and n not in RUNTIME:
                lines.append(f"sig {self.where[n]:X} {g} {f} " + " ".join(f"{r} {z}" for r, z in outs if z))
        todo = []
        for n, (at, z) in self.mine.items():
            a = self.address(n)
            if not a or a not in size:
                lines.append(f"local {at:X} {z:X}")
            elif only is None or n in only:
                kinds, ret, rs, *_ = self.sigs.get(n, ("", "v", 4))
                todo.append(n)
                lines.append(f"fn {n} {a:X} {size[a]:X} {at:X} {z:X} {kinds or '-'} {ret} {rs}")
        open(self.out + ".job", "w").write("\n".join(lines) + "\n")
        return todo

    def proved(self, results):
        """names an equal function proves: its own, and those of the functions it calls"""
        out = []
        for n, (state, text, _) in results.items():
            m = re.search(r"original=(\d+)/(\d+) ours=(\d+)/(\d+)", text)
            if state != "SAME" or not m or m[1] != m[2] or m[3] != m[4] or " weak" in text:
                continue
            sec, v, z = next((s, v, z) for q, s, v, z, _ in self.obj.functions() if q == n)
            if int(m[2]) >= 12:
                out.append((n, self.address(n), int(m[2])))
            for off, t, sym, _ in self.obj.relocs.get(sec, ()):
                q = self.obj.symbols[sym][0]
                if t in (10, 18) and v <= off < v + z and q in self.where and self.where[q] not in self.fake.values() \
                        and not OURS <= self.where[q] < UNKNOWN_DATA:
                    out.append((q, self.where[q], 0))
        return out

    def learn(self, text, size, taken):
        """(name, address) when a difference is only that our symbol sits elsewhere than the original's"""
        c = re.search(r"goes to ([0-9A-F]{8}).*ours to ([0-9A-F]{8})", text) or \
            re.search(r"(?: is|struct with) ([0-9A-F]{8})(?: at byte \d+)?, ours ([0-9A-F]{8})", text)
        if not c:
            return None
        a, b = int(c[1], 16), int(c[2], 16)
        name = next((n for n, x in self.fake.items() if x == b), None)
        if name is None:
            found = [(n, z, kind) for n, s, v, z, kind, _ in self.obj.symbols if n and s in self.base and self.base[s] + v == b
                     and kind in (1, 2)]
            if len(found) != 1:
                return None
            name, z, kind = found[0]
            if kind == 1:  # data: ours must hold the same, apart from addresses
                raw = DATA.get(a, z)
                own = self.image[b - OURS:b - OURS + z]
                if raw is None or not 4 <= z <= 0x4000:
                    return None
                for k in range(0, z - 3, 4):
                    x, y = int.from_bytes(raw[k:k + 4], "big"), int.from_bytes(own[k:k + 4], "big")
                    if x != y and not (0x02000000 <= x < 0x10300000 and OURS <= y < 0x10300000):
                        return None
                return (name, a) if a not in taken else None
        if name not in self.sigs or a not in size or a in taken:
            return None
        return name, a

    def check(self, size, builtins, only=None, runs=200, verbose=False):
        results = {}
        for _ in range(12):
            self.link()
            todo = self.job(size, only, runs, verbose, builtins)
            r = subprocess.run([os.path.join(WORK, "engine"), self.out + ".job"], capture_output=True, text=True, timeout=300)
            if r.returncode:
                raise SystemExit(f"the engine stopped ({r.returncode}) in {self.path}: {r.stdout[-300:]}")
            taken, learned, text, votes = set(self.bind.values()), {}, None, collections.Counter()
            for x in r.stdout.splitlines():
                m = re.match(r"(SAME|DIFF|NORUN) (\S+) ?(.*)", x)
                if m:
                    results[m[2]] = [m[1], m[3], []]
                    text = results[m[2]][2]
                    pair = self.learn(x, size, taken) if m[1] == "DIFF" else None
                    if pair:
                        votes[pair] += 2
                elif x.startswith("FIRST "):  # before a callee was run in place of being called
                    pair = self.learn(x, size, taken)
                    if pair:
                        votes[pair] += 1
                elif text is not None:
                    text.append(x)
            for (n, a), _ in votes.most_common():
                if n not in learned and a not in taken:
                    learned[n] = a
                    taken.add(a)
            if not learned:
                break
            self.bind.update(learned)
        rev = {a: n for n, a in self.where.items() if a > 0xFFFF}
        for k, v in results.items():
            v[1] = re.sub(r"\b([0-9A-F]{8})\b", lambda q: f"{q[1]}<{rev[int(q[1], 16)]}>" if int(q[1], 16) in rev else q[1], v[1])
        return results, todo


def prepare():
    os.makedirs(WORK, exist_ok=True)
    engine, src = os.path.join(WORK, "engine"), os.path.join(ROOT, "tools", "check", "engine.cpp")
    if not os.path.exists(engine) or os.path.getmtime(engine) < os.path.getmtime(src):
        subprocess.run(["g++", "-O2", "-std=c++20", src, "-o", engine], check=True)
    rpx = Rpx()
    for s in ("text", "rodata", "data"):
        p = os.path.join(WORK, s + ".bin")
        if not os.path.exists(p):
            open(p, "wb").write(rpx.by_name["." + s].data)
    size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
    builtins = {n: v for n, v, sec, _ in rpx.symbols if n in RUNTIME and v}
    return size, builtins


class DATA:
    """the original's constants and initialised data"""
    parts = None

    @classmethod
    def get(cls, at, n):
        cls.parts = cls.parts or [(a, open(os.path.join(WORK, p + ".bin"), "rb").read()) for a, p in
                                  ((0x10000000, "rodata"), (0x100D3B00, "data"))]
        return next((d[at - a:at - a + n] for a, d in cls.parts if a <= at and at - a + n <= len(d)), None)


SHARED = None


def one(path):
    known, size, builtins, only, runs, verbose = SHARED
    u = Unit(path, known)
    res, todo = u.check(size, builtins, {n for n in u.sigs if only in n} if only else None, runs, verbose)
    return [(u.address(n), n, *r) for n, r in res.items()], len(u.mine) - len(todo), u.bind, u.proved(res)


def safe(path):
    try:
        return path, one(path)
    except (SystemExit, Exception) as e:
        return path, str(e)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--runs", type=int, default=200)
    ap.add_argument("--only")
    ap.add_argument("--all", metavar="PART", help="every matched file whose path fits this pattern; results go to build/results.csv")
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    global SHARED
    size, builtins = prepare()
    known = names()
    SHARED = known, size, builtins, a.only, a.runs, a.v
    files = a.files if a.all is None else sorted({f for f, _ in known[2] if re.search(a.all, f)})
    rows, count, bad, proved = [], collections.Counter(), [], []
    with multiprocessing.get_context("fork").Pool(min(len(files), 10)) as pool:
        for path, r in pool.imap(safe, files):
            if isinstance(r, str):
                bad.append(f"{path}: {r if a.all is None else r[:200]}")
                continue
            res, without, bind, proof = r
            proved += [(path, *x) for x in proof]
            count.update(x[2] for x in res)
            rows += [(f"{at:08X}", path, n, state, text) for at, n, state, text, _ in res]
            if a.all is None:
                print(f"== {path}: {dict(collections.Counter(x[2] for x in res))}, {without} without an address")
                for at, n, state, text, more in sorted(res):
                    print(f"{state:5} {at:08X} {n[:70]} {text}")
                    if a.v:
                        print("\n".join(more))
                if a.v and bind:
                    print("learned:", {n: f"{x:08X}" for n, x in bind.items()})
    if a.all is not None:
        old = os.path.join(ROOT, "build", "results.csv")
        if os.path.exists(old):  # what this sweep did not touch stays
            rows += [tuple(r.values()) for r in csv.DictReader(open(old)) if r["file"] not in set(files)]
        with open(os.path.join(ROOT, "build", "results.csv"), "w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(("address", "file", "name", "state", "text"))
            w.writerows(sorted(rows))
        votes = collections.defaultdict(collections.Counter)
        for _, n, at, _ in set(proved):
            votes[n][at] += 1
        taken = collections.defaultdict(collections.Counter)
        for n, v in votes.items():
            at, k = v.most_common(1)[0]
            if k >= 0.7 * sum(v.values()):
                taken[at][n] = k
        fixed = {n: f"{at:08X}" for at, v in taken.items() for n, k in v.items() if k >= 0.4 * v.most_common(1)[0][1]}
        old = os.path.join(ROOT, "build", "proved.json")
        if os.path.exists(old):
            fixed = {n: x for n, x in json.load(open(old)).items() if n not in votes} | fixed
        json.dump(fixed, open(os.path.join(ROOT, "build", "proved.json"), "w"), indent=0, sort_keys=True)
        print(f"{len(files)} files, {dict(count)}, {len(bad)} files failed, {len(fixed)} names proved")
    print("\n".join(bad[:12]))


if __name__ == "__main__":
    main()
