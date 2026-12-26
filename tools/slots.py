"""Virtual functions HD added: how the table slots of indirect calls shift against the reference, by votes.

  tools/slots.py [text in the file or function name] [vtable pointer's member offset, such as 62C]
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
text = sys.argv[1] if len(sys.argv) > 1 else ""
where = int(sys.argv[2], 16) if len(sys.argv) > 2 else None


def slots(code):
    table, target, ctr, out = {}, {}, None, []
    for (w,) in struct.iter_unpack(">I", code):
        op, d, a, v = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xFFFF
        if op == 32:
            if a in table and v & 7 == 4:
                target[d] = table[a], v
            else:
                target.pop(d, None)
            table[d] = v
        elif w & 0xFC1FFFFF == 0x7C0903A6:
            ctr = target.get(d)
        elif w == 0x4E800421 and ctr:
            out.append(ctr)
    return out


objs, votes = {}, collections.defaultdict(collections.Counter)
for r in csv.DictReader(open(os.path.join(ROOT, "build", "matches.csv"))):
    if float(r["score"]) < 3 or text not in r["file"] + r["name"]:
        continue
    if r["file"] not in objs:
        o = Obj(os.path.join(ROOT, "build", "ref", str(refbuild.VERSION), r["file"] + ".o"))
        objs[r["file"]] = {n: o.data[s][v:v + z] for n, s, v, z, _ in o.functions()}
    a = int(r["address"], 16)
    x, y = slots(objs[r["file"]][r["name"]]), slots(rpx.bytes_at(a, size[a]))
    if len(x) == len(y):
        for (p, i), (q, j) in zip(x, y):
            if where is None or q == where:
                votes[p, q, i][(j - i) // 8] += 1
for (p, q, i), v in sorted(votes.items()):
    print(f"pointer at {p:X} -> {q:X}, slot {(i - 4) // 8 - 1}: " + ", ".join(f"{d:+} x{n}" for d, n in v.most_common(3)))
