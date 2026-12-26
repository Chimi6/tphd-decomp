"""Writes config/progress.csv (address,file,name,state) from the last matching and tools/check.py --all.

verified: the checker found no difference and every instruction ran on both sides
written:  no difference, but some instructions never ran
named:    the matcher is sure which function it is, but it differs from the source we have
"""
import collections
import csv
import os
import re

from rpx import ROOT


def main():
    build = os.path.join(ROOT, "build")
    match = {(r["address"], r["name"]): r for r in csv.DictReader(open(os.path.join(build, "matches.csv")))}
    rows = {}
    for (at, name), r in match.items():
        if float(r["score"]) > 3 and float(r["gap"]) > 0.5:
            rows[at] = (r["file"], name, "named")
    unsure = 0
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
        rows[at] = (r["file"], name, "verified" if whole else "written")
    with open(os.path.join(ROOT, "config", "progress.csv"), "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(("address", "file", "name", "state"))
        w.writerows((at, *rows[at]) for at in sorted(rows))
    print(dict(collections.Counter(r[2] for r in rows.values())), f"left out as too small to tell apart: {unsure}")


if __name__ == "__main__":
    main()
