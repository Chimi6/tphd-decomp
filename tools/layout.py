"""The members of a class with their offsets, as our compiler lays them out, HD headers included.

  tools/layout.py <source file> <class> [from] [to]
"""
import os
import re
import subprocess
import sys

import refbuild
from rpx import ROOT


def layout(path, name):
    first = [os.path.join(ROOT, i) for i in ("include", "src", "include/revolution", "libs/JSystem/include")]
    mine = os.path.exists(os.path.join(ROOT, path))
    cmd = [*refbuild.CLANG, *refbuild.arguments(path, refbuild.VERSION, first), "-DTPHD=1", "-fsyntax-only", "-Xclang",
           "-fdump-record-layouts-complete", os.path.join(ROOT if mine else refbuild.TP, path)]
    out = subprocess.run(cmd, cwd=refbuild.TP, capture_output=True, text=True, errors="replace").stdout
    for block in out.split("*** Dumping AST Record Layout")[1:]:
        rows = [x for x in block.splitlines() if "|" in x]
        if rows and re.fullmatch(rf"(?:class|struct|union) {re.escape(name)}(?: .*)?", rows[0].split("|", 1)[1].strip()):
            return rows
    return []


if __name__ == "__main__":
    lo, hi = (int(x, 16) for x in (sys.argv[3:5] + ["0", "FFFFFF"][len(sys.argv[3:5]):]))
    for r in layout(sys.argv[1], sys.argv[2]):
        at, text = r.split("|", 1)
        at = at.strip().split(":")[0]
        if not at or lo <= int(at) <= hi:
            print(f"{int(at):6X} {text}" if at else r)
