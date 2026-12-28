"""Writes the progress page's data, page/functions.csv: one row per function, no code and no game data.

address,size,area,file,name,state     state: 0 to do, 1 named, 2 written, 3 verified, 4 copy of a verified one
Names and states come from config/progress.csv (address,file,name,state).
"""
import bisect
import collections
import csv
import json
import os

from rpx import ROOT

STATES = {"named": 1, "written": 2, "verified": 3, "copy": 4}


def area_of(path):
    if path.startswith("src/d/actor/"):
        return "Actors"
    if path.startswith("libs/JSystem/"):
        return "JSystem engine"
    if path.startswith("src/Z2Audio"):
        return "Sound"
    if path.startswith("libs/"):
        return "Other libraries"
    return "Game core"


def main():
    build = os.path.join(ROOT, "build")
    funcs = json.load(open(os.path.join(build, "functions.json")))
    files = {int(a): f for a, (f, _) in json.load(open(os.path.join(build, "files.json"))).items()}
    done = {}
    with open(os.path.join(ROOT, "config", "progress.csv")) as f:
        for r in csv.DictReader(f):
            a = int(r["address"], 16)
            done[a] = (r["name"], STATES[r["state"]])
            files[a] = r["file"]
    known = sorted(files)
    out, total = [], collections.Counter()
    for a, size in funcs:
        name, state = done.get(a, ("", 0))
        if a in files:
            area, file = area_of(files[a]), files[a].rsplit("/", 1)[-1]
        else:  # not placed: its area is known where the files on both sides agree
            i = bisect.bisect(known, a)
            near = {area_of(files[known[k]]) for k in (i - 1, i) if 0 <= k < len(known)}
            area = near.pop() if len(near) == 1 and 0 < i < len(known) else "Not placed yet"
            file = ""
        out.append((f"{a:08X}", size, area, file, name, state))
        total[state] += size
    with open(os.path.join(ROOT, "page", "functions.csv"), "w", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(("address", "size", "area", "file", "name", "state"))
        w.writerows(out)
    code = sum(total.values())
    print(f"{len(out)} functions, {code} bytes; verified {total[3] / code:.2%}, written {total[2] / code:.2%}, "
          f"named {total[1] / code:.2%}, copies of verified ones {total[4] / code:.2%}")
    by = collections.Counter()
    for r in out:
        by[r[2]] += r[1]
    print({k: f"{v / code:.0%}" for k, v in by.most_common()})


if __name__ == "__main__":
    main()
