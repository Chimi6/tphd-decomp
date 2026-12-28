"""Finds the source file of each start-up function and adds it to config/symbols.csv.

The executable has a table of these functions, in link order, and a file's start-up function is its last one. So between two
of them lie the functions of the second one's file, and of files that have none. A file is taken if it is the only one there
of which at least four in five verified functions lie in that stretch. The name says only whose function it is:
whether it does the same as ours is for tools/check.py to find out.
"""
import bisect
import collections
import csv
import json
import os

from rpx import ROOT, Rpx


def table(rpx, size):
    """the last thing in .rodata, with a zero at its end"""
    ro = rpx.by_name[".rodata"].data
    word = lambda i: int.from_bytes(ro[i:i + 4], "big")
    end = len(ro)
    while word(end - 4) not in size:
        end -= 4
    at = end
    while word(at - 4) in size:
        at -= 4
    return sorted(word(i) for i in range(at, end, 4))


def main():
    size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
    starts = table(Rpx(), size)
    symbols = os.path.join(ROOT, "config", "symbols.csv")
    rows = list(csv.DictReader(open(symbols)))
    taken = {int(r["address"], 16) for r in rows} | {r["file"] for r in rows if r["name"].startswith("_GLOBAL__sub_I_")}
    inside, where = collections.defaultdict(collections.Counter), collections.defaultdict(collections.Counter)
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "progress.csv"))):
        i = bisect.bisect_left(starts, int(r["address"], 16))
        if r["state"] == "verified" and i < len(starts) and not r["name"].endswith((".part", ".copy")) and "_GLOBAL__" not in r["name"]:
            inside[i][r["file"]] += 1
            where[r["file"]][i] += 1
    new = []
    for i, at in enumerate(starts):
        whole = [f for f in inside[i] if inside[i][f] >= 0.8 * sum(where[f].values())]
        if len(whole) == 1 and whole[0].endswith(".cpp") and at not in taken and whole[0] not in taken:
            new.append(f"{at:08X},{whole[0]},_GLOBAL__sub_I_{os.path.basename(whole[0])}\n")
    with open(symbols, "a", newline="") as f:
        f.writelines(new)
    print(f"{len(starts)} start-up functions, {sum(size[a] for a in starts)} bytes; {len(new)} placed now, {sum(a in taken for a in starts)} before")


if __name__ == "__main__":
    main()
