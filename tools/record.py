"""Writes config/progress.csv (address,file,name,state) from the last matching and tools/check.py --all.

verified: the checker found no difference and every instruction ran on both sides
written:  no difference, but some instructions never ran
copy:     the same code as a verified inline function, once more for another source file (tools/copies.py)
named:    the matcher is sure which function it is, but it differs from the source we have

What our source has in one function can be several in the original. Such a part has no name of its own: it is listed as
NAME.part, with the state of what ran of it inside the function that was found equal.
"""
import collections
import csv
import os
import re

import copies
from check import INLINE
from rpx import ROOT


def main():
    build = os.path.join(ROOT, "build")
    match = {(r["address"], r["name"]): r for r in csv.DictReader(open(os.path.join(build, "matches.csv")))}
    rows = {}
    for (at, name), r in match.items():
        if float(r["score"]) > 3 and float(r["gap"]) > 0.5:
            rows[at] = (r["file"], name, "named")
    unsure, parts, pinned = 0, {}, collections.defaultdict(set)
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"))):
        pinned[r["name"]].add(r["address"])
    rows = {at: r for at, r in rows.items() if at in pinned.get(r[1], (at,))}  # what we know beats the matcher
    for r in csv.DictReader(open(os.path.join(build, "results.csv"))):
        at, name = r["address"], r["name"]
        if r["state"] != "SAME":
            continue
        ran = re.search(r"original=(\d+)/(\d+) ours=(\d+)/(\d+)", r["text"])
        # tiny functions look alike: equal behaviour does not say which one it is
        if int(ran[2]) < 6 and ((at, name) not in match or float(match[at, name]["gap"]) < 0.5):
            unsure += 1
            continue
        whole = ran[1] == ran[2] and ran[3] == ran[4] and " weak" not in r["text"] and " order=" not in r["text"]
        whole = whole and not name.startswith("_GLOBAL__sub_I_")  # a constructor left out of these is not noticed yet
        rows[at] = (r["file"], name, "verified" if whole else "written")
        if " weak" not in r["text"] and " order=" not in r["text"]:
            for x, n, m in re.findall(r" part=([0-9A-F]{8}):(\d+)/(\d+)", r["text"]):
                if int(x, 16) not in INLINE:
                    parts[x] = max(parts.get(x, ("", "", "")), (r["file"], name + ".part", "verified" if n == m else "written"), key=lambda p: (p[2] == "verified", p[2]))
    known = {a for v in pinned.values() for a in v}
    count = 0
    for x, p in parts.items():
        if x not in known and rows.get(x, ("", "", "named"))[2] == "named":
            rows[x] = p
            count += 1
    # a part that was verified inside its function stays so while that function is equal, also when the checker had no need to look into it this time
    sound = {(p, n) for p, n, s in rows.values() if s != "named"}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "progress.csv"))):
        if r["name"].endswith(".part") and r["state"] == "verified" and (r["file"], r["name"][:-5]) in sound and r["address"] not in known:
            if rows.get(r["address"], ("", "", "named"))[2] == "named":
                rows[r["address"]] = (r["file"], r["name"], "verified")
                count += 1
    found, left = copies.find(copies.Code(), {at: r for at, r in rows.items()})
    rows.update((f"{a:08X}", (f, n, "copy")) for a, (f, n, _) in found.items())
    print("equal to a verified one, but not counted:", {k: len(v) for k, v in left.items()})
    with open(os.path.join(ROOT, "config", "progress.csv"), "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(("address", "file", "name", "state"))
        w.writerows((at, *rows[at]) for at in sorted(rows))
    print(dict(collections.Counter(r[2] for r in rows.values())), f"left out as too small to tell apart: {unsure}, parts: {count}")


if __name__ == "__main__":
    main()
