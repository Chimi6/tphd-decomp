"""Does the checker notice mistakes? Breaks one instruction in functions that passed and counts how often it still passes.

  tools/check_selftest.py [pattern of the files] [number of files] [part of the function's name]      after tools/check.py --all
"""
import collections
import csv
import multiprocessing
import os
import random
import re
import subprocess
import sys

import check
from rpx import ROOT

ROUNDS = 6


def broken(w, rng):
    """(kind, a wrong instruction close to w), or None where a change may well mean nothing"""
    op, a, low = w >> 26, w >> 16 & 31, w & 0xFFFF
    if op == 14 and a not in (1, 2, 13):
        return "constant or address", w & 0xFFFF0000 | (low + rng.choice((1, 4))) & 0xFFFF
    if op in (10, 11):
        return "compared constant", w & 0xFFFF0000 | (low + 1) & 0xFFFF
    if 32 <= op <= 55 and op not in (46, 47) and a != 1:
        return "member offset", w & 0xFFFF0000 | (low + 4) & 0xFFFF
    if op == 16 and w >> 21 & 31 in (4, 12):
        return "condition", w ^ 0x01000000
    if op == 59 and w >> 1 & 31 in (20, 21):
        return "float add/subtract", w ^ 2
    if op == 59 and w >> 1 & 31 == 25:
        return "float multiply", w & ~0x7FE | (w >> 6 & 31) << 11 | 21 << 1
    if op == 31 and w >> 1 & 1023 == 266:
        return "add", w & ~0x7FE | 40 << 1
    if op == 18 and w & 1:
        return "call left out", 0x60000000
    if op in (36, 38, 44, 52) and a != 1:
        return "store left out", 0x60000000
    return None


def run(u, size, names, builtins):
    """the engine's lines; a change can make a function run for ever: then each function on its own"""
    u.job(size, set(names), 200, False, builtins)
    try:
        r = subprocess.run([check.ENGINE, u.out + ".job"], capture_output=True, text=True, timeout=300 if len(names) > 1 else 60)
    except subprocess.TimeoutExpired:
        if len(names) > 1:
            return [x for n in names for x in run(u, size, [n], builtins)]
        return [("NORUN", n, " too slow") for n in names]
    return re.findall(r"^(SAME|DIFF|NORUN) (\S+)(.*)", r.stdout, re.M)


def one(path):
    known, size, builtins, passed = SHARED
    u = check.Unit(path, known)
    u.check(size, builtins, passed[path], 1)
    u.out += ".selftest"
    rng, out = random.Random(path), []
    for _ in range(ROUNDS):
        u.link()
        image, kinds = bytearray(u.image), {}
        for n in passed[path]:
            at, z = u.mine[n]
            places = []
            for p in range(at - check.OURS, at - check.OURS + z, 4):
                b = broken(int.from_bytes(image[p:p + 4], "big"), rng)
                if b and b[0] == "call left out":  # a debug message is no part of the comparison
                    d = int.from_bytes(image[p:p + 4], "big") & 0x03FFFFFC
                    if p + check.OURS + d - ((d & 0x02000000) << 1) in {u.where[m] for m in check.MESSAGES if m in u.where}:
                        continue
                if b and n.startswith("_GLOBAL__") and b[0] == "constant or address":  # what is only told to the list for the end of the program
                    q = next((q for q in range(p, at - check.OURS + z, 4) if image[q] >> 2 == 18 and image[q + 3] & 1), None)
                    d = int.from_bytes(image[q:q + 4], "big") & 0x03FFFFFC if q else 0
                    if q and q + check.OURS + d - ((d & 0x02000000) << 1) == u.where.get("__cxa_atexit"):
                        b = "for the end of the program", b[1]
                if b:
                    places.append((p, *b))
            if places:
                p, kind, w = rng.choice(places)
                old = image[p:p + 4].hex()
                image[p:p + 4] = w.to_bytes(4, "big")
                kinds[n] = kind, f"+{p + check.OURS - at:X} {old}->{w:08x}"
        u.image = bytes(image)
        for state, n, text in run(u, size, kinds, builtins):
            m = re.search(r"original=(\d+)/(\d+) ours=(\d+)/(\d+)", text)
            if state == "NORUN" or state == "SAME" and (" weak" in text or " order=" in text or m[1] != m[2] or m[3] != m[4]):  # would not be recorded as verified
                state = "DIFF"
            out.append((state, *kinds[n], path, n))
    for e in (".job", ".img"):
        os.remove(u.out + e)
    return out


def main():
    global SHARED
    pattern, count = sys.argv[1] if len(sys.argv) > 1 else "", int(sys.argv[2]) if len(sys.argv) > 2 else 60
    part = sys.argv[3] if len(sys.argv) > 3 else ""
    size, builtins = check.prepare()
    passed = collections.defaultdict(set)
    for r in csv.DictReader(open(os.path.join(ROOT, "build", "results.csv"))):
        m = re.search(r"original=(\d+)/(\d+) ours=(\d+)/(\d+)", r["text"])
        if r["state"] == "SAME" and m[1] == m[2] and m[3] == m[4] and int(m[4]) >= 6 and re.search(pattern, r["file"]) and part in r["name"] \
                and " weak" not in r["text"] and " order=" not in r["text"]:  # only what counts as verified
            passed[r["file"]].add(r["name"])
    files = random.Random(1).sample(sorted(passed), min(count, len(passed)))
    SHARED = check.names(), size, builtins, passed
    total, missed, examples = collections.Counter(), collections.Counter(), []
    with multiprocessing.get_context("fork").Pool(int(os.environ.get("JOBS", 8))) as pool:
        for rows in pool.imap_unordered(one, files):
            for state, kind, what, path, n in rows:
                total[kind] += 1
                if state != "DIFF":
                    missed[kind] += 1
                    examples.append(f"{kind}: {n[:60]} {what} ({state})")
    for k, n in total.most_common():
        print(f"{k:22} {n - missed[k]:5} of {n:5} noticed")
    print(f"all: {1 - sum(missed.values()) / max(1, sum(total.values())):.1%} of {sum(total.values())}")
    print("\n".join(sorted(random.Random(2).sample(examples, min(24, len(examples))))))


if __name__ == "__main__":
    main()
