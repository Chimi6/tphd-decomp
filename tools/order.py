"""The order in which the original's compiler puts a file's functions, worked out from our source.

It walks the calls: a function comes after everything it calls directly. The walk starts from the functions nobody
calls, first the static ones, then the others, both in the order of the source. A function whose address is only
taken does not count as called. Inline functions of headers are part of the walk: each file has its own copies.

  tools/order.py <source>      prints the order
  tools/order.py --all         works it out for every file, for tools/match.py
"""
import json
import multiprocessing
import os
import re
import subprocess
import sys

import refbuild
from rpx import ROOT

sys.setrecursionlimit(100000)


def places(main):
    """file -> its place in the source, for the parts a file includes"""
    out = {}

    def scan(path, at):
        out.setdefault(os.path.realpath(path), at)
        try:
            text = open(path, errors="replace").read().split("\n")
        except OSError:
            return
        for i, l in enumerate(text, 1):
            m = re.match(r'\s*#\s*include\s*"([^"]+\.(?:inc|cpp|c))"', l)
            if m:
                for d in (os.path.dirname(path), os.path.join(ROOT, "src"), os.path.join(refbuild.TP, "src"), os.path.join(refbuild.TP, "include")):
                    if os.path.exists(os.path.join(d, m[1])):
                        scan(os.path.join(d, m[1]), at + (i,))
                        break
    scan(main, ())
    return out


def graph(path, version=None, extra=()):
    """function -> (kind, [what it calls], source position); kind: static, extern or inline"""
    version = version or refbuild.VERSION
    first = [os.path.join(ROOT, i) for i in ("include", "src", "libs/JSystem/include")]
    src = os.path.join(ROOT if os.path.exists(os.path.join(ROOT, path)) else refbuild.TP, path)
    out = os.path.join(ROOT, "build", "order", path + ".ll")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    r = subprocess.run([*refbuild.CLANG, *refbuild.arguments(path, version, first), "-DTPHD=1", *extra, "-gline-tables-only",
                        "-Xclang", "-disable-llvm-passes", "-S", "-emit-llvm", src, "-o", out], cwd=refbuild.TP, capture_output=True, text=True, errors="replace")
    if r.returncode:
        return None
    defs, cur, nodes, tables, pointers = {}, None, {}, {}, set()
    for l in open(out, errors="replace"):
        if l.startswith("define "):
            n = re.search(r'@"?([^"( ]+)"?\(', l)[1]
            d = re.search(r"!dbg !(\d+)", l)
            cur = defs[n] = ["inline" if re.search(r"\b(linkonce|weak)", l) else "static" if " internal " in l else "extern", [], d and d[1], []]
        elif l.startswith("}"):
            cur = None
        elif cur is not None:
            t = re.search(r'\b(?:call|invoke)\b[^@%]*?(?:%\S+ )?@"?([\w.$]+)"?\(', l)
            if t and not t[1].startswith("llvm."):
                cur[1].append(t[1])
            pointers.update(re.findall(r"ptrtoint \(ptr @(\w+) to", l))
            for x in re.findall(r'@"?([\w.$]+)"?', l):
                if x in tables and x not in cur[3]:
                    cur[3].append(x)
        elif l.startswith("@"):
            m = re.match(r'@"?([\w.$]+)"? = (.*)', l)
            pointers.update(re.findall(r"@(_Z\w+)", m[2]) if m else ())
            used = re.findall(r"@(_Z\w+)", m[2]) if m and not m[1].startswith("_ZTV") else ()
            if used:
                tables[m[1]] = used
        elif l.startswith("!"):
            m = re.match(r"!(\d+) = (.*)", l)
            if m and ("DISubprogram(" in m[2] or "DIFile(" in m[2]):
                nodes[m[1]] = m[2]
    os.remove(out)
    for f in defs.values():
        f[3] = [x for t in f[3] for x in tables[t]]
    for n, f in defs.items():
        f.append(n in pointers)
    spot = places(src)
    for n, f in defs.items():
        s = nodes.get(f[2]) or ""
        file, line = re.search(r"file: !(\d+)", s), re.search(r"line: (\d+)", s)
        d = nodes.get(file[1], "") if file else ""
        name, folder = re.search(r'filename: "([^"]*)"', d), re.search(r'directory: "([^"]*)"', d)
        where = os.path.realpath(os.path.join(folder[1] if folder else "", name[1])) if name else ""
        f[2] = (*spot[where], int(line[1])) if where in spot and line else None
    return defs


def order(defs):
    called = {x for n, f in defs.items() for x in f[1] if x != n}
    place = {f: i for i, f in enumerate(defs)}
    strong = sorted((f for f in defs if defs[f][0] != "inline"), key=lambda f: (defs[f][2] is None, defs[f][2] or (), place[f]))
    reached = set()

    def reach(f):
        todo = [f]
        while todo:
            f = todo.pop()
            if f in defs and f not in reached:
                reached.add(f)
                todo += defs[f][1]
    static = {f for f in defs if defs[f][0] == "static"}
    listed = {x for f in defs.values() for x in f[3]} & static  # in a table that a function uses
    roots = [f for f in strong if (f not in called or f in static) and f not in listed]
    for f in roots:
        reach(f)
    for f in strong:  # functions that call each other, and nobody else calls
        if f not in reached:
            roots.append(f)
            reach(f)
    rank = {f: i for i, f in enumerate(strong)}
    roots.sort(key=lambda f: (f not in static, rank[f]))
    out, seen, later = [], set(), []

    def visit(f):
        if f in seen or f not in defs:
            return
        seen.add(f)
        for x in defs[f][1]:
            visit(x)
        for x in defs[f][3]:  # functions in a table it uses: static ones come now, others when the walk from this start is over
            if x in static:
                visit(x)
            else:
                later.append(x)
        out.append(f)
    for f in [*roots, *strong, *defs]:
        visit(f)
        while later:
            visit(later.pop(0))
    return out


def one(path):
    defs = graph(path)
    return path, order(defs) if defs else None


if __name__ == "__main__":
    if sys.argv[1] == "--all":
        with multiprocessing.get_context("fork").Pool(int(os.environ.get("JOBS", 6))) as pool:
            found = {p: o for p, o in pool.imap_unordered(one, list(refbuild.sources(())), chunksize=4) if o}
        json.dump(found, open(os.path.join(ROOT, "build", "order.json"), "w"))
        print(f"the order of {len(found)} files")
        sys.exit()
    d = graph(sys.argv[1])
    for f in order(d):
        print(f"{d[f][0]:6} {'.'.join(map(str, d[f][2] or ())):>8} {f}")
