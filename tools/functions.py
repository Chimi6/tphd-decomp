"""Finds every function of Zelda.rpx. Writes build/functions.json: [[address, size], ...] and prints checks.

A start is: a call target, a pointer from data, an address taken in code, or
the first instruction after a function's end. A function ends at a return or a jump away, once no branch inside
it reaches further.
"""
import json
import os
import struct
import sys

from rpx import ROOT, R_ADDR16_LO, R_ADDR32, Rpx

BLR, BCTR = 0x4E800020, 0x4E800420


def branch(word, addr):
    """target of b/bl/bc, or None"""
    op = word >> 26
    if op == 18:
        d = word & 0x03FFFFFC
        d -= (d & 0x02000000) << 1
    elif op == 16:
        d = word & 0xFFFC
        d -= (d & 0x8000) << 1
    else:
        return None
    return (d if word & 2 else addr + d) & 0xFFFFFFFF


def find(rpx):
    text = rpx.text
    lo, hi = text.addr, text.addr + text.size
    code = struct.unpack(f">{text.size // 4}I", text.data)
    lo_refs, taken = {}, set()
    for a, t, g, _ in rpx.relocations(".text"):
        if t == R_ADDR16_LO:
            lo_refs[a & ~3] = g
            if lo <= g < hi:
                taken.add(g)
    pointers = {}
    for sec in (".rodata", ".data"):
        for a, t, g, _ in rpx.relocations(sec):
            if t == R_ADDR32 and lo <= g < hi:
                pointers[a] = g
    # a switch is a computed jump into a row of branches right behind it: `bctr; b case0; b case1; ...`
    cases = {}
    for i, w in enumerate(code):
        at = lo + 4 * i
        if w == BCTR and at + 4 in taken:
            taken.discard(at + 4)
            count = None
            for k in range(1, 24):  # the range check: cmplwi rX, last case
                if code[i - k] >> 26 == 10:
                    count = (code[i - k] & 0xFFFF) + 1
                    break
            row = i + 1
            while row < len(code) and code[row] >> 26 == 18 and not code[row] & 3 and (
                    count is None or row - i <= count):
                row += 1
            cases[at] = [lo + 4 * k for k in range(i + 1, row)]
    starts = {lo} | taken | set(pointers.values())
    for i, w in enumerate(code):
        if w >> 26 == 18 and w & 1:
            g = branch(w, lo + 4 * i)
            if lo <= g < hi:
                starts.add(g)
    out, i, n = [], 0, len(code)
    order = sorted(starts)
    nexts = iter(order[1:] + [hi])
    limit = next(nexts)
    while i < n:
        begin, reach = lo + 4 * i, 0
        while limit <= begin:
            limit = next(nexts)
        while True:
            at, w = lo + 4 * i, code[i]
            op, i = w >> 26, i + 1
            if op in (16, 18) and not w & 1:
                g = branch(w, at)
                if begin <= g < limit:
                    reach = max(reach, g)
            elif w == BCTR:
                reach = max([reach] + [g for g in cases.get(at, ()) if g < limit])
            ends = w in (BLR, BCTR) or (op == 18 and not w & 1)
            if at + 4 >= limit or (ends and reach <= at):
                break
        out.append((begin, lo + 4 * i - begin))
    return out, starts, cases


if __name__ == "__main__":
    rpx = Rpx()
    funcs, starts, cases = find(rpx)
    os.makedirs(os.path.join(ROOT, "build"), exist_ok=True)
    json.dump(funcs, open(os.path.join(ROOT, "build", "functions.json"), "w"))
    begins = {a for a, _ in funcs}
    bctr = sum(w == BCTR for (w,) in struct.iter_unpack(">I", rpx.text.data))
    print(f"{len(funcs)} functions, {sum(s for _, s in funcs)} of {rpx.text.size} bytes")
    print(f"{len(starts)} referenced starts, {len(starts - begins)} of them not a function's start")
    print(f"{len(cases)} switches among {bctr} indirect jumps")
    # a function nobody refers to, that does not look like one, hints at a wrong cut
    odd = [a for a, _ in funcs if a not in starts]
    print(f"{len(odd)} functions without a reference")
    print("largest:", [(hex(a), s) for a, s in sorted(funcs, key=lambda f: -f[1])[:5]])
    sizes = sorted(s for _, s in funcs)
    print("median size", sizes[len(sizes) // 2], "| up to 8 bytes:", sum(s <= 8 for s in sizes))
    if starts - begins:
        sys.exit("some referenced starts lie inside a function")
