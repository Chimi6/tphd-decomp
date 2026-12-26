"""Give a class HD's member offsets: put in or take out bytes where members.py sees a shift, and keep what helps.

  tools/fit.py [class ...]        headers are changed in include/; without a class: all that seem to differ

Every change is tested: the files that show the class must have more functions that behave the same than before.
"""
import collections
import csv
import json
import os
import re
import subprocess
import sys

import layout
import members
import refbuild
from rpx import ROOT, Rpx

NOTE = "// HD: not named yet, the place is only known roughly"


def tops(path, name):
    """[(offset, end, type, member)], size"""
    out, size = [], 0
    rows = layout.layout(path, name)
    for r in rows:
        m = re.match(r"\s*(\d+)(?::\S+)? \|   (\S.*)", r)
        if m:
            t = re.match(r"(.*?)\s+(\w+)$", m[2])
            out.append([int(m[1]), None, t[1] if t and "(" not in m[2] else "base", t[2] if t and "(" not in m[2] else None])
        m = re.search(r"\[sizeof=(\d+)", r)
        size = int(m[1]) if m else size
    for x, y in zip(out, out[1:] + [[size]]):
        x[1] = y[0]
    return out, size


def header(name):
    """(path inside the include folder, text) of the class"""
    pat = re.compile(rf"^(?:class|struct) {re.escape(name)}\b[^;]*\{{", re.M)
    for top in (os.path.join(ROOT, "include"), os.path.join(refbuild.TP, "include"),
                os.path.join(refbuild.TP, "libs", "JSystem", "include")):
        for d, _, fs in os.walk(top):
            for f in fs:
                p = os.path.join(d, f)
                text = open(p, errors="surrogateescape").read()
                if pat.search(text):
                    return os.path.relpath(p, top), text
    return None, None


def body(text, name):
    m = re.search(rf"^(?:class|struct) {re.escape(name)}\b[^;]*\{{", text, re.M)
    return m.end(), text.index("\n}", m.end())


def declared(text, name, member):
    """(start, end) of the line that declares the member"""
    a, b = body(text, name)
    found = [m for m in re.finditer(rf"^[^\n(]*\b{re.escape(member)}\b\s*(?:\[[^\n]*\]\s*)*;[^\n]*\n", text[a:b], re.M)
             if not re.match(r"\s*(?:return|static)\b", m[0])]
    return (a + found[-1].start(), a + found[-1].end()) if found else None


def targets(pairs, rows, size):
    """{member: offset in the original} where the evidence agrees with its neighbours"""
    votes = collections.OrderedDict()
    for a, b, s in pairs:
        if a >= size:
            break
        for lo, hi, _, n in rows:
            if lo <= a < hi and n:
                votes.setdefault(n, collections.Counter())[b - a] += s
    runs = []
    for n, v in votes.items():
        d, s = v.most_common(1)[0]
        if runs and runs[-1][0] == d:
            runs[-1][1] += s
            runs[-1][2].append(n)
        else:
            runs.append([d, s, [n]])
    # a run with little behind it, between two that agree, is noise
    changed = True
    while changed:
        changed = False
        for i, (d, s, l) in enumerate(runs):
            if s < 1.5 or abs(d) > 0x800 or (0 < i < len(runs) - 1 and runs[i - 1][0] == runs[i + 1][0] and s < runs[i - 1][1] + runs[i + 1][1]):
                del runs[i]
                if 0 < i < len(runs) and runs[i - 1][0] == runs[i][0]:
                    runs[i - 1][1] += runs[i][1]
                    runs[i - 1][2] += runs[i][2]
                    del runs[i]
                changed = True
                break
    start = {n: lo for lo, _, _, n in rows if n}
    return [(l[0], start[l[0]] + d) for d, s, l in runs], runs


def score(files):
    env = dict(os.environ, JOBS="3")
    out = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "check.py"), "--runs", "60", *files], capture_output=True,
                         text=True, env=env, cwd=ROOT).stdout
    return sum(int(x) for x in re.findall(r"'SAME': (\d+)", out)), out.count("== ")


def fit(name, rows_of, functions):
    files = collections.Counter(r["file"] for r in rows_of)
    main = files.most_common(1)[0][0]
    rows, size = tops(main, name)
    want, runs = targets(functions, rows, size)
    if not rows or not any(d for d, _, _ in runs):
        return
    rel, text = header(name)
    print(f"{name} in {rel}: " + ", ".join(f"{l[0]} {d:+X}" for d, _, l in runs), flush=True)
    if not rel:
        return
    p = os.path.join(ROOT, "include", rel)
    before = text if os.path.exists(p) else None
    use = [f for f, _ in files.most_common(3)]
    was = score(use)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    done = []
    for member, goal in want:
        rows, _ = tops(main, name)
        k = next((i for i, r in enumerate(rows) if r[3] == member), None)
        if k is None:
            break
        d = goal - rows[k][0]
        if d == 0:
            continue
        tries = []
        if d > 0:
            at = declared(text, name, member)
            if at:
                tries.append(text[:at[0]] + f"    u8 field_hd_0x{rows[k][0]:x}[0x{d:X}];  {NOTE}\n" + text[at[0]:])
        else:
            for lo, hi, kind, n in reversed(rows[max(0, k - 12):k]):
                at = n and declared(text, name, n)
                if not at:
                    continue
                line = text[at[0]:at[1]]
                if re.match(r"(?:u8|s8|char)\[\d+\]", kind) and hi - lo > -d:
                    tries.append(text[:at[0]] + re.sub(r"\[[^\n]*\]", f"[0x{hi - lo + d:X}]", line, count=1) + text[at[1]:])
                elif 0 <= hi - lo + d < 4 or hi - lo == -d:
                    tries.append(text[:at[0]] + text[at[1]:])
        for t in tries:
            open(p, "w", errors="surrogateescape").write(t)
            now, _ = tops(main, name)
            if any(r[3] == member and r[0] == goal for r in now) and compiles(main):
                text = t
                done.append((member, d))
                break
        else:
            open(p, "w", errors="surrogateescape").write(text)
            print(f"    stopped at {member} {d:+X}")
            break
    now = score(use) if done else was
    good = now[1] == was[1] and now[0] > was[0]
    print(f"    {len(done)} changes, the same: {was[0]} -> {now[0]} {'kept' if good else 'taken back'}", flush=True)
    if not good:
        if before is None:
            if os.path.exists(p):
                os.remove(p)
        else:
            open(p, "w", errors="surrogateescape").write(before)


def compiles(path):
    first = [os.path.join(ROOT, i) for i in ("include", "src", "include/revolution", "libs/JSystem/include")]
    ours = os.path.join(ROOT, path)
    return subprocess.run([*refbuild.CLANG, *refbuild.arguments(path, refbuild.VERSION, first), "-DTPHD=1", "-fsyntax-only",
                           ours if os.path.exists(ours) else os.path.join(refbuild.TP, path)], cwd=refbuild.TP, capture_output=True).returncode == 0


def main():
    rpx = Rpx()
    size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
    classes = collections.defaultdict(list)
    for r in csv.DictReader(open(os.path.join(ROOT, "build", "matches.csv"))):
        c = members.of(r["name"])
        if c and float(r["score"]) >= 2 and (len(sys.argv) < 2 or c in sys.argv[1:]):
            classes[c].append(r)
    for c, rows in sorted(classes.items()):
        if len(rows) >= 2:
            try:
                fit(c, rows, members.pairs(rows, rpx, size))
            except (ValueError, IndexError) as e:
                print(f"{c}: {e}")


if __name__ == "__main__":
    main()
