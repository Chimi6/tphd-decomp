"""Disassembles functions of the HD game to the screen: tools/disasm.py <address or name> [--ref file]  (never commit the output)"""
import csv
import json
import os
import sys

from capstone import CS_ARCH_PPC, CS_MODE_32, CS_MODE_BIG_ENDIAN, CS_MODE_PS, Cs

import check
from rpx import ROOT, R_ADDR16_LO, Rpx

rpx, md = Rpx(), Cs(CS_ARCH_PPC, CS_MODE_32 | CS_MODE_BIG_ENDIAN | CS_MODE_PS)
md.skipdata = True
size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
check.IMPORTS.update(rpx.imports())
code, data, local = check.names()
name = {a: n for (f, n), a in local.items()} | {a: n for n, a in {**data, **code}.items()}
for n, v, _, _ in rpx.symbols:
    name.setdefault(v, n)
refs = {a & ~3: g for a, t, g, _ in rpx.relocations(".text") if t == R_ADDR16_LO}
for q in sys.argv[1:]:
    at = int(q, 16) if all(c in "0123456789abcdefABCDEFx" for c in q) else next(a for a, n in name.items() if q in n and a in size)
    print(f"{at:08X} {name.get(at, '')} {size[at]} bytes")
    for i in md.disasm(rpx.bytes_at(at, size[at]), at):
        note = ""
        if i.mnemonic in ("bl", "b") and int(i.op_str, 16) in name:
            note = name[int(i.op_str, 16)]
        g = refs.get(i.address)
        if g:
            raw = rpx.bytes_at(g, 40) or b""
            text = raw.split(b"\0")[0]
            import struct
            note = name.get(g, f"{g:08X}")
            if i.mnemonic == "lfs" and raw:
                note += f" = {struct.unpack('>f', raw[:4])[0]:g}"
            elif len(text) > 3 and all(32 <= c < 127 for c in text):
                note += f' "{text.decode()}"'
        print(f"{i.address:08X}  {i.mnemonic:8} {i.op_str:26} {note}"[:150].rstrip())
