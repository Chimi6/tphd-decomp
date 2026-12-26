"""Where HD's members and globals sit compared with the reference: votes over all matched functions.

  tools/shifts.py member <low> <high> [text in the function's name]
"""
import collections
import csv
import json
import os
import struct
import sys

import refbuild
from objfile import Obj
from rpx import ROOT, Rpx

rpx = Rpx()
size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
low, high = int(sys.argv[2], 16), int(sys.argv[3], 16)
text = sys.argv[4] if len(sys.argv) > 4 else ""


def members(code):
    out = []
    for (w,) in struct.iter_unpack(">I", code):
        if (32 <= w >> 26 <= 55 or w >> 26 == 14) and (w >> 16 & 31) > 2 and low <= w & 0xFFFF <= high:
            v = (w >> 26, w & 0xFFFF)
            if v not in out:
                out.append(v)
    return out


objs, votes = {}, collections.defaultdict(collections.Counter)
for r in csv.DictReader(open(os.path.join(ROOT, "build", "matches.csv"))):
    if float(r["score"]) < 3 or text not in r["file"] + r["name"]:
        continue
    if r["file"] not in objs:
        o = Obj(os.path.join(ROOT, "build", "ref", str(refbuild.VERSION), r["file"] + ".o"))
        objs[r["file"]] = o, {n: o.data[s][v:v + z] for n, s, v, z, _ in o.functions()}
    a = int(r["address"], 16)
    x, y = members(objs[r["file"]][1][r["name"]]), members(rpx.bytes_at(a, size[a]))
    if len(x) == len(y):
        for (p, i), (q, j) in zip(sorted(x), sorted(y)):
            if p == q:
                votes[i][j - i] += 1
for i, v in sorted(votes.items()):
    print(f"{i:X}: " + ", ".join(f"{d:+X} x{n}" for d, n in v.most_common(4)))
