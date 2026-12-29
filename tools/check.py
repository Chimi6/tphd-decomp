"""Checks our functions against the original ones: the same inputs must give the same results, writes and calls.

  tools/check.py [-v] [--runs N] [--only text] <source file> ...
A path that exists in src/ or libs/ here is ours; otherwise the reference's own file is tried as it is.
Names come from config/symbols.csv, then from the matcher (build/matches.csv). See docs/verification.md.
"""
import argparse
import bisect
import collections
import csv
import functools
import hashlib
import json
import multiprocessing
import os
import pickle
import re
import struct
import subprocess
import sys

import refbuild
from objfile import Obj
from rpx import R_REL24, ROOT, Rpx
sys.path.append(os.path.join(ROOT, "tools", "check"))
import scenes

WORK = os.path.join(ROOT, "build", "check")
OURS, UNKNOWN_CODE, UNKNOWN_DATA = 0x03000000, 0x03800000, 0x0C000000  # within reach of a call
HELPERS = 0x02C42EFC, 0x02C43288  # the compiler's routines that save and restore registers
FORMAT = 60  # of the cached units: raise it when compile_unit or Types changes
MESSAGES = {"OSReport", "OSReport_Error", "OSReport_Warning", "OSReport_FatalError", "OSReport_System", "OSVReport", "_Z9JUTReportiiPKcz", "printf",
            "__cxa_atexit"}  # debug messages, and destructors the game never gets to: no part of the comparison
RUNTIME = MESSAGES | {"memcpy", "__memcpy", "memset", "memmove", "PSMTXCopy", "strcmp", "strcpy", "strcat", "strlen", "strchr", "strrchr", "strncmp", "strncpy", "memcmp"}  # done by the engine itself: often built into the caller


ENGINE = None
WRITES = []  # what the functions can change, for those that do not change just anything: see check/writes.cpp
# system functions that leave the game's memory alone (those that let other threads run are not among them)
HARMLESS = set("""AXGetDeviceMode COSWarn DCFlushRange DCInvalidateRange DCStoreRange DCStoreRangeNoSync OSConsoleWrite OSGetConsoleType
    OSGetCurrentThread OSGetStackPointer OSGetSystemInfo OSGetSystemTime OSGetThreadPriority OSGetTick OSGetTime OSReport OSVReport OSPanic
    OSCoherencyBarrier OSMemoryBarrier OSEnforceInorderIO OSIsThreadTerminated OSIsHomeButtonMenuEnabled OSEnableHomeButtonMenu
    IMIsDimEnabled MEMGetAllocatableSizeForExpHeapEx VPADControlMotor VPADStopMotor WPADControlMotor bspGetHardwareVersion""".split())
KEEPS = set()  # functions that leave r3 as it is
SIZE, BUILTINS = {}, {}  # the original's functions; its memcpy and the like
HOMES = {}  # function -> the object file of the reference that has it
SIZES = {}  # function -> how long the reference is, over all files
JUMPS = {}  # function of the original that is nothing but a jump -> where to
USES = {}  # function of the original -> the argument registers it reads (r3-r10: bits 0-7, f1-f8: bits 8-15)
TWINS = set()  # names several files give to different things
IMPORTS = {}  # the system's functions -> the stubs the original calls them through
HINTS = {}  # (file, name) -> address the matcher is not sure of: used last, where calls do not say otherwise


# the compiler's routines for arrays of objects and for clearing memory: run as a part of their caller
NEVER = "_Znwm", "_Znwmi", "_ZnwmP7JKRHeapi", "_Znam", "_Znami", "_ZnamP7JKRHeapi", "_ZdlPv", "_ZdaPv", \
    "_ZN17JASGenericMemPool5allocEm"  # the sound classes' own "new"
PURE = 0x02C3CED4  # what a table has for a function that only derived classes have
INLINE = 0x02C3C6E4, 0x02C3C570, 0x02C3C81C, 0x02C3C734, 0x02C42908


def pair_up(code):
    """the original has one constructor and one destructor a class: both of our variants have its address"""
    for n in list(code):
        for one, two in (("C1E", "C2E"), ("D1E", "D2E")):
            if two in n:
                code[n.replace(two, one)] = code[n]
            elif one in n:
                code.setdefault(n.replace(one, two), code[n])


ONLY_CALLER = {}  # function -> the one function that calls it
PINNED = set()  # names from config/symbols.csv
POINTERS = {"MEMAllocFromDefaultHeapEx", "MEMFreeToDefaultHeap"}  # imported variables: they sit among the imported functions


def pair(n):
    """a constructor's or destructor's other name"""
    for x, y in (("C1E", "C2E"), ("D1E", "D2E")):
        if x in n or y in n:
            return n.replace(x, y) if x in n else n.replace(y, x)
    return n


NO_ARGUMENTS = {"OSGetTime", "OSGetSystemTime", "OSGetTick", "OSGetCurrentThread", "OSGetStackPointer", "OSDisableInterrupts", "OSGetConsoleType"}


def plain_name(n):
    # outside of a class and without arguments, such as _Z15fpcM_Managementv
    m = re.fullmatch(r"_ZL?(\d+)(\w+)", n)
    return bool(m) and m[2][int(m[1]):] == "v"


def split_arguments(s):
    """"f(int, A<b, c>)" -> ["int", "A<b, c>"]; None: not a function with an argument list"""
    s = s.removesuffix(" const")
    if not s.endswith(")"):
        return None
    out, depth, end = [], 0, len(s) - 1
    for i in range(len(s) - 1, -1, -1):
        depth += (s[i] in ")>") - (s[i] in "(<")
        if depth == 1 and s[i] == ",":
            out.append(s[i + 1:end].strip())
            end = i
        elif not depth:
            out.append(s[i + 1:end].strip())
            return [x for x in out[::-1] if x and x != "void"]


SCALAR_SIZES = {"bool": 1, "signed char": 1, "unsigned char": 1, "short": 2, "unsigned short": 2, "int": 4, "unsigned int": 4, "long": 4, "unsigned long": 4,
                "float": 4, "long long": 8, "unsigned long long": 8, "double": 8}


def results_through_arguments(sigs, names):
    """for functions that are only declared, so without type information: which arguments point to a number or pointer the callee can set, from the name"""
    names = [n for n in names if n.startswith("_Z")]
    plain = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True).stdout.split("\n")
    for n, s in zip(names, plain):
        args, (kinds, _, _, _, _, outs, _) = split_arguments(s), sigs[n]
        if not args or outs or "..." in args or not 0 <= len(kinds) - len(args) <= 2:
            continue
        g = 0
        for i, k in enumerate(kinds):
            x = args[i - (len(kinds) - len(args))] if i >= len(kinds) - len(args) else ""
            if k == "p" and x[-1:] in "*&" and x[:-1]:
                size = 4 if x[:-1].endswith("*") else SCALAR_SIZES.get(x[:-1])
                if size and g < 32:
                    outs.append((g, size))
            g += {"f": 0, "d": 0, "l": 2 + (g & 1)}.get(k, 1)


def most_arguments(where, exact=None):
    """address -> which of the argument registers (as in USES) a function with that name can have at most; exact: gets those whose name tells it for certain"""
    todo = [n for n, a in where.items() if n.startswith("_Z") and not n.startswith(("_ZT", "_ZG", "_ZZ")) and a < OURS]
    plain = subprocess.run(["c++filt"], input="\n".join(todo), capture_output=True, text=True).stdout.split("\n")
    out = {}
    for n, s in zip(todo, plain):
        args = split_arguments(s)
        if args is None or "..." in args:
            continue
        g = f = 0
        whole = re.search(r"[CD][0-3]E", n) and re.match(r"(.*::)?(~?)(\w+)\(", s)  # a constructor or destructor: it has an object, and its result has no place
        if whole and re.search(r"(^|::)%s(<.*>)?::~?%s\($" % (whole[3], whole[3]), s[:whole.end()]) and all(x in WIDE or x in SCALARS or x in ("float", "double") or x.endswith(("*", "&")) for x in args):
            g, empty = 2 if whole[2] else 1, 0
            for x in args:
                if x in WIDE and g & 1:  # 64 bits start at an odd register: the one before holds nothing
                    empty, g = empty | 1 << g, g + 1
                g += 0 if x in ("float", "double") else 2 if x in WIDE else 1
            f = sum(x in ("float", "double") for x in args)
            out[where[n]] = out.get(where[n], 0) | (1 << min(g, 8)) - 1 & ~empty | ((1 << min(f, 8)) - 1) << 8
            if exact is not None and not whole[2] and g <= 8 and f <= 8:
                exact[where[n]] = g, f, 0xFFFF & ~empty
            continue
        for x in args:
            if x in ("float", "double"):
                f += 1
            elif x.endswith(("*", "&", ")")) or x in SCALARS:
                g += 1
            else:  # 64 bits with the unused register before them, or a class of up to two registers
                g += 3
        g += 2  # the object and the place of the result
        out[where[n]] = out.get(where[n], 0) | (1 << min(g, 8)) - 1 | ((1 << min(f, 8)) - 1) << 8
    return out


WIDE = {"long long", "unsigned long long"}
# functions of the compiler and the system that no source declares: how many arguments they take, all of them in r3 and up
FIXED = {"__udivdi3": 4, "__divdi3": 4, "__umoddi3": 4, "__moddi3": 4, "__floatdisf": 2, "__floatdidf": 2, "__floatundisf": 2, "__floatundidf": 2, "_ZdlPv": 1, "_ZdaPv": 1,
         "OSSendMessage": 3, "OSReceiveMessage": 3, "OSJamMessage": 3, "OSCreateThread": 8, "OSJoinThread": 2, "__gh_set_errno": 1}
SCALARS = {"bool", "char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int", "long", "unsigned long"}


def save(path, what, **how):
    """In one step: another check may be reading the file."""
    new = f"{path}.new{os.getpid()}"
    with open(new, "w") as f:
        json.dump(what, f, **how)
    os.replace(new, path)


def names():
    """(name -> address of code, name -> address of data, (file, name) -> address)"""
    code, data, local = {}, {}, {}
    p = os.path.join(ROOT, "build", "bound.json")
    if os.path.exists(p):
        code.update({n: int(a, 16) for n, a in json.load(open(p)).items() if not n.startswith(("_ZL", "_ZN12_GLOBAL__N_1", "__cxx_global_var_init"))})
    p = os.path.join(ROOT, "build", "matches.csv")
    if os.path.exists(p):
        rows = [(r["file"], r["name"], int(r["address"], 16), float(r["score"]), float(r["gap"])) for r in csv.DictReader(open(p))]
        area = {}
        rows = [r for r in rows if not r[1].startswith("__cxx_global_var_init")]  # every file has functions with these names, the original has none
        for f, n, x, score, gap in rows:
            if score > 3 and gap > 0.5:
                local[f, n] = x
                area[f] = min(x, area.get(f, (x, x))[0]), max(x, area.get(f, (x, x))[1])
        for f, n, x, score, gap in rows:  # a weak match counts only near the sure ones of its file
            if (f, n) not in local and score > 1 and (f not in area or area[f][0] - 0x4000 <= x <= area[f][1] + 0x4000):
                HINTS[f, n] = x
    p = os.path.join(ROOT, "build", "data.json")
    if os.path.exists(p):
        for f, n, a in json.load(open(p)):
            if not f:  # private data is placed while checking, see place_data
                data[n] = a
    p = os.path.join(ROOT, "build", "learned.json")
    if os.path.exists(p):  # variables several files placed at the same address
        found = {n: int(a, 16) for n, a in json.load(open(p)).items()}
        data = {n: a for n, a in data.items() if a not in found.values()}
        data.update(found)
    with open(os.path.join(ROOT, "config", "symbols.csv")) as f:
        rows = list(csv.DictReader(f))
        shared = collections.defaultdict(set)  # equal small functions became one in the original: each of their names stays
        for r in rows:
            if "D0Ev" not in r["name"]:
                shared[int(r["address"], 16)].add(r["name"])
        for r in rows:
            a = int(r["address"], 16)
            PINNED.update((r["name"], pair(r["name"])))
            same = set() if "D0Ev" in r["name"] else shared[a]
            for n in [n for n, x in code.items() if x == a and n not in same]:  # what we know beats what the matcher voted for
                del code[n]
            for n in [n for n, x in HINTS.items() if x == a]:
                del HINTS[n]
            for n in [n for n, x in local.items() if x == a and n[1] != r["name"] and n[1] not in same]:
                del local[n]
            if r["file"]:
                local[r["file"], r["name"]] = a
            else:
                (code if 0x02000000 <= a < 0x10000000 and r["name"] not in POINTERS else data)[r["name"]] = a
    pair_up(code)
    for n in MESSAGES:
        code.pop(n, None)
    for n, a in IMPORTS.items():
        for x in [x for x, y in code.items() if y == a]:
            del code[x]
    code.update(IMPORTS)
    return code, data, local


def compile_unit(path, extra=()):
    """clang to IR (for the signatures) and to an object"""
    mine = os.path.exists(os.path.join(ROOT, path))
    out = os.path.join(WORK, path) + "".join(extra)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    cache = f"{out}.{FORMAT}.pickle"
    try:  # compile again only when something it was made from has changed
        stamp = os.path.getmtime(cache)
        used = open(out + ".d").read().replace("\\\n", " ").split(":", 1)[1].split()
        headers = max((os.path.getmtime(d) for t in ("include", "src", "libs") for d, _, _ in os.walk(os.path.join(ROOT, t))), default=0)
        if stamp > headers and all(os.path.getmtime(os.path.join(refbuild.TP, x)) < stamp for x in
                                 [*used, refbuild.CLANG[0], refbuild.__file__]):
            return out, *pickle.load(open(cache, "rb"))
    except (OSError, IndexError, EOFError, pickle.PickleError):
        pass
    first = [os.path.join(ROOT, i) for i in ("include", "src", "include/revolution", "libs/JSystem/include")]
    src = os.path.join(ROOT if mine else refbuild.TP, path)
    if path.startswith("tools/inline/"):  # functions that are only there to be written out: not one in place of another
        extra = (*extra, "-Xclang", "-mno-constructor-aliases", "-fno-inline")
    if path.endswith(".cpp"):  # by the same name, for the start-up function has it
        whole = os.path.join(out + ".d.src", os.path.basename(path))
        os.makedirs(os.path.dirname(whole), exist_ok=True)
        text = f'#include "{src}"\n#include "{os.path.join(ROOT, "tools", "template_statics.h")}"\n'
        if not os.path.exists(whole) or open(whole).read() != text:
            open(whole, "w").write(text)
        src = whole
    r = subprocess.run([*refbuild.CLANG, *refbuild.arguments(path, refbuild.VERSION, first), "-g", "-DTPHD=1", "-fwrapv-pointer", *extra,
                        "-MD", "-MF", out + ".d", "-S", "-emit-llvm", src, "-o", out + ".ll"], cwd=refbuild.TP, capture_output=True, text=True, errors="replace")
    if r.returncode:
        raise SystemExit("does not compile: " + path + "\n" + "\n".join(
            x for x in r.stderr.splitlines() if "error" in x or "note" in x)[:3000])
    join_starts(out + ".ll")
    filled = filled_at_start(out + ".ll")
    mark_calls(out + ".ll")
    r = subprocess.run([*refbuild.CLANG, "--target=powerpc-unknown-eabi", "-mcpu=750", "-O2", "-ffunction-sections", "-fdata-sections", "-Wno-everything", "-mllvm", "-ppc-global-merge=false",
                        "-Rpass-analysis=stack-frame-layout", "-fno-caret-diagnostics", "-c", out + ".ll", "-o", out + ".o"], stderr=subprocess.PIPE, text=True, errors="replace")
    if r.returncode:
        raise SystemExit("does not compile: " + path + "\n" + r.stderr[-3000:])
    made = Obj(out + ".o"), Types(out + ".ll").sigs
    made[0].filled = filled
    made[0].frames = {}  # function -> where its local variables lie, counted from the caller's stack pointer, and how long they are
    for part in r.stderr.split("\nFunction: ")[1:]:
        found = re.findall(r"Offset: \[SP-(\d+)\], Type: Variable, Align: \d+, Size: (\d+)", part)
        if found:
            made[0].frames[part.split("\n", 1)[0].strip()] = [(int(x), int(z)) for x, z in found]
    os.remove(out + ".ll")
    pickle.dump(made, open(cache, "wb"))
    return out, *made


SMALL = {"i1": 1, "signext i8": 2, "zeroext i8": 3, "signext i16": 4, "zeroext i16": 5}  # as in the engine's narrow()


def keeps_r3(code, size):
    """a small function that calls nothing and never writes r3: the original's compiler goes on using r3 after calling it"""
    for w in code:
        op, d, a = w >> 26, w >> 21 & 31, w >> 16 & 31
        if op in (16, 18) and (w & 1 or op == 18 and not 0 <= (w & 0x3FFFFFC) < size) or op == 19 and w & 0x7FF not in (0x20, 0) and w & 1:
            return False
        if op == 19 and w >> 1 & 0x3FF == 528 or op == 46 and d <= 3:  # a jump through ctr, lmw
            return False
        if op in (7, 8, 12, 13, 14, 15, 32, 33, 34, 35, 40, 41, 42, 43) and d == 3 or op in (20, 21, 23, *range(24, 30)) and a == 3:
            return False
        if op in (33, 35, 37, 39, 41, 43, 45, 49, 51, 53, 55, 57, 61) and a == 3 or op == 31 and (d == 3 or a == 3) and w >> 1 & 0x3FF not in (0, 32):
            return False
    return True


def small(head):
    """what a function returns when it is less than a word"""
    m = re.search(r"\b(?:(signext|zeroext) )?(?:\w+\([^)]*\) |noundef )*(i1|i8|i16)\s*$", head.strip())
    return 0 if not m else 1 if m[2] == "i1" else SMALL.get(f"{m[1]} {m[2]}", 0)


def extent(t, named):
    """size and alignment of an LLVM type"""
    t = t.strip()
    if t in named:
        return extent(named[t], named)
    m = re.match(r"\[(\d+) x (.*)\]$", t)
    if m:
        size, align = extent(m[2], named)
        return int(m[1]) * size, align
    if t.startswith(("{", "<{")):
        packed, at, most = t[0] == "<", 0, 1
        for x in Types.split(t.strip("<>")[1:-1]):
            size, align = extent(x, named)
            align = 1 if packed else align
            at, most = (at + align - 1) // align * align + size, max(most, align)
        return (at + most - 1) // most * most, most
    size = {"i1": 1, "i8": 1, "i16": 2, "i64": 8, "double": 8, "opaque": 0}.get(t, 4)
    return size, size or 1


def join_starts(path):
    """the original's compiler makes one start-up function a file: first the file's own variables, then the static members of templates"""
    text = open(path, errors="replace").read()
    m = re.search(r"^@llvm\.global_ctors = .*$", text, re.M)
    todo = re.findall(r"ptr @([^\s,]+), ptr", m[0]) if m else []
    first = [n for n in todo if n.strip('"').startswith("_GLOBAL__sub_I_")]
    if not todo or todo == first:
        return
    name = first[0] if first else "_GLOBAL__sub_I_" + os.path.basename(re.search(r'^source_filename = "(.*)"', text, re.M)[1])
    if first:
        text = text.replace("@" + name, "@__own_variables")
        todo = ["__own_variables"] + [n for n in todo if n != name]
    entry = f"@llvm.global_ctors = appending global [1 x {{ i32, ptr, ptr }}] [{{ i32, ptr, ptr }} {{ i32 65535, ptr @{name}, ptr null }}]"
    text = re.sub(r"^@llvm\.global_ctors = .*$", lambda _: entry, text, count=1, flags=re.M)
    text += f"\ndefine internal void @{name}() {{\n" + "".join(f"  call void @{n}() alwaysinline\n" for n in todo) + "  ret void\n}\n"
    open(path, "w").write(text)


def filled_at_start(path):
    """the variables that the start-up code writes to or gives to a call, other than the list of what to destroy at the end"""
    out, inside = set(), False
    for x in open(path, errors="replace"):
        if x.startswith("define"):
            inside = re.search(r"@(_GLOBAL__|__own_variables|__cxx_global_var_init)", x)
        elif inside and "@__cxa_atexit(" not in x:
            m = re.search(r"\bcall .*?@(?:llvm\.mem\w+[\w.]*\((.*?),|[^(]+\((.*))", x) or re.match(r"\s+store .*, (ptr .*)", x) or re.match(r"\s+%\S+ = (getelementptr .*)", x)
            if m:
                out |= {n.strip('"') for n in re.findall(r'@("[^"]+"|[\w.$]+)', next(g for g in m.groups() if g))}
    return out


def mark_calls(path):
    """an instruction without effect in front of each call through a pointer tells the engine its arguments"""
    out = []
    text = open(path, errors="replace").read()
    bools = set(re.findall(r"^(!\d+) = !{i8 0, i8 2}$", text, re.M))
    named, local = dict(re.findall(r'^(%\S+) = type (.*)$', text, re.M)), {}
    for x in text.splitlines(True):
        if x.startswith("define"):
            local = {}
        m = re.match(r"\s+(%\S+) = alloca (.*?), align", x)
        if m:
            local[m[1]] = extent(m[2], named)[0]
        m = re.match(r"\s+%\S+ = load i8, ptr ([%@][^,]+), .*!range (!\d+)", x)
        if m and m[2] in bools:  # and one in front of each read of a bool, which only ever holds 0 or 1
            out.append(f'  call void asm sideeffect "dcbt 0,$0", "r"(ptr {m[1]})\n')
        m = re.match(r"\s+(?:%\S+ = )?(?:tail |notail )?call (.*?)(%[\w.]+|@_Z\w*Pv\w*)\((.*)\)[^()]*$", x) if "call " in x else None  # by name: only those that fill a "void*"
        if m and "..." not in m[1]:
            g = f = gaps = 0
            outs = []  # local variables whose address the callee gets, and the place for what it returns: it fills them
            for q in Types.split(m[3]):
                if q.startswith(("float", "double")):
                    f += 1
                elif q.startswith("i64"):
                    if g & 1 and g < 8:  # it starts at an odd register: the one before is not used
                        gaps |= 0x1000 << (g >> 1)
                    g += (g & 1) + 2
                else:
                    s = re.search(r"sret\((.*?)\) ", q)
                    size = extent(s[1], named)[0] if s else local.get(q.split()[-1], 0) if q.startswith("ptr") and "byval" not in q else 0
                    if g < 8 and 0 < size <= 0x800:
                        outs.append((g + 3, size))
                    g += 1
            code = gaps | 0x800 | small(m[1]) << 8 | min(f, 8) << 4 | min(g, 8)
            if m[2][0] == "@" and not outs:
                out.append(x)
                continue
            out.append(f'  call void asm sideeffect "twi 0,0,{code}", ""()\n')
            out += [f'  call void asm sideeffect "twi 0,{r},{size}", ""()\n' for r, size in outs]
        out.append(x)
    open(path, "w").writelines(out)


class Types:
    """Signatures of everything a unit defines or calls, from its LLVM IR"""

    def __init__(self, path):
        self.meta, self.sigs, untyped = {}, {}, []
        lines = open(path, errors="replace").read().splitlines()
        for x in lines:
            m = re.match(r"^(!\d+) = (?:distinct )?(.*)", x)
            if m:
                self.meta[m[1]] = m[2]
        for x in lines:
            if x.startswith(("define ", "declare ")):
                m = re.search(r'@("[^"]+"|[\w.$]+)\(', x)
                if m and not m[1].startswith("llvm."):
                    self.sigs[m[1].strip('"')] = self.signature(x, m)
                    if x.startswith("declare") and "!dbg" not in x:
                        untyped.append(m[1].strip('"'))
                    if m[1].strip('"').endswith("EPA4_f") and self.sigs[m[1].strip('"')][0] == "p" and not self.sigs[m[1].strip('"')][5]:
                        self.sigs[m[1].strip('"')][5].append((0, 48))  # a static function without type information: its one argument is a matrix
        for x in lines:  # a constructor that is another one under a second name
            m = re.match(r'@("[^"]+"|[\w.$]+) = .*\balias .*@("[^"]+"|[\w.$]+)$', x)
            if m and m[2].strip('"') in self.sigs:
                self.sigs.setdefault(m[1].strip('"'), self.sigs[m[2].strip('"')])
        results_through_arguments(self.sigs, untyped)

    def field(self, node, name):
        m = re.search(rf"\b{name}: (![0-9]+|\d+|\"[^\"]*\"|\w+)", self.meta.get(node, ""))
        return m[1] if m else None

    def size(self, node, depth=0):
        """bytes behind a type, or 0 when it is not known"""
        if not node or depth > 9:
            return 0
        s = self.field(node, "size")
        if s:
            return int(s) // 8
        return self.size(self.field(node, "baseType"), depth + 1)

    def pointee(self, node, depth=0):
        """(bytes, const) of what a pointer type points to; None for other types"""
        text = self.meta.get(node, "")
        if depth > 9 or not text.startswith("!DIDerivedType"):
            return None
        if re.search(r"tag: DW_TAG_(pointer|reference)_type", text):
            to = self.field(node, "baseType")
            const, row = "DW_TAG_const_type" in self.meta.get(to, ""), to
            for _ in range(4):
                if not self.meta.get(row or "", "").startswith("!DIDerivedType"):
                    break
                row = self.field(row, "baseType")
            size = self.size(to)
            if size == 16 and "DW_TAG_array_type" in self.meta.get(row or "", ""):  # a matrix: the type names only its first row
                size = 48
                const = const or "DW_TAG_const_type" in self.meta.get(self.field(row, "baseType") or "", "")
            return size, const, "DIFlagArtificial" in text
        return self.pointee(self.field(node, "baseType"), depth + 1)

    @staticmethod
    def split(args):
        out, depth, cur = [], 0, ""
        for c in args:
            depth += c in "([{<"
            depth -= c in ")]}>"
            if c == "," and not depth:
                out.append(cur.strip())
                cur = ""
            else:
                cur += c
        return out + [cur.strip()] if cur.strip() else out

    def signature(self, line, m):
        depth, i = 1, m.end()
        while depth:
            depth += line[i] == "("
            depth -= line[i] == ")"
            i += 1
        params = self.split(line[m.end():i - 1])
        dbg = re.search(r"!dbg (!\d+)", line)
        types = []
        if dbg:
            arr = self.field(self.field(dbg[1], "type") or "", "types")
            types = re.findall(r"!\d+|null", self.meta.get(arr, "")[2:]) if arr else []
        kinds, outs, g, f, k = "", [], 0, 0, 1
        for q in params:
            if q == "...":
                continue
            sret = "sret(" in q
            node = None
            if not sret and k < len(types):
                node = types[k]
                k += 1
            if q.startswith("float"):
                kinds, f = kinds + "f", f + 1
            elif q.startswith("double"):
                kinds, f = kinds + "d", f + 1
            elif q.startswith("ptr"):
                if sret:
                    outs.append((g, self.size(types[0]) if types else 12))
                elif node:
                    p = self.pointee(node)
                    if p and p[0] == 1 and not p[1] and re.search(r'name: "char"', self.meta.get(self.field(node, "baseType") or "", "")):
                        outs.append((300 + g, 1))  # a buffer for a text
                    elif p and 0 < p[0] <= 0x40 and not p[1] and not p[2]:
                        outs.append((g, p[0]))
                    elif p and 0 < p[0] <= 0x800 and not p[1]:  # this, or something big: only when it is a local variable
                        outs.append((200 + g, p[0]))
                    # what the callee only reads (100 + register): const, or a class passed by value
                    size = p[0] if p and p[1] and not p[2] else 0 if p else self.size(node)
                    if 0 < size <= 0x40 and g < 8:
                        outs.append((100 + g, size))
                kinds, g = kinds + ("r" if sret else "t" if g == 0 and node and (self.pointee(node) or (0, 0, 0))[2] else "y" if "byval" in q or "dead_on_return" in q else "p"), g + 1
            elif q.startswith("i64"):
                g += g & 1
                kinds, g = kinds + "l", g + 2
            else:
                t = q.split()[0]
                kinds += {"i1": "b", "i8": "c" if "signext" in q else "C", "i16": "s" if "signext" in q else "S"}.get(t, "i")
                g += 1
        head = line[:m.start()]
        r = re.search(r"\b(void|float|double|ptr|i\d+)\s*$", re.sub(r"(range|dereferenceable|dereferenceable_or_null)\([^)]*\)", "", head).strip())
        r = r[1] if r else "void"
        size = {"i1": 1, "i8": 1, "i16": 2, "i64": 8}.get(r, 4)
        node = types[0] if types and r in ("i32", "i64") else None
        while node and self.meta.get(node, "").startswith("!DIDerivedType") and re.search("DW_TAG_(typedef|const_type)", self.meta[node]):
            node = self.field(node, "baseType")
        if node and re.search(r"!DICompositeType\(tag: DW_TAG_(structure|class|union)", self.meta.get(node, "")):
            size = 100 + self.size(node)  # in registers
        return kinds, "v" if r == "void" else "f" if r in ("float", "double") else "p" if r == "ptr" else "i", size, g, f, outs, small(head)


def twin_tables(a, b, size):
    """are two tables of virtual functions the same class's: as many slots, and functions as long in each?"""
    def slots(at):
        out = []
        while len(out) < 400:
            raw = DATA.get(at + 8 * len(out), 8)
            if raw is None:
                break
            adj, _, to = struct.unpack(">hhI", raw)
            if out and to not in size and to:
                break
            out.append((adj, size.get(to, 0)))
        return out
    x, y = slots(a), slots(b)
    return len(x) > 2 and x == y


def is_table(a, z, size):
    """could there be a table of virtual functions of z bytes?"""
    raw = DATA.get(a, z)
    if raw is None or len(raw) < 16:
        return False
    slots = list(struct.iter_unpack(">hhI", raw[:len(raw) & ~7]))
    return slots[0][:2] == (0, 0) and slots[0][2] not in size and slots[1][2] in size and all(to == 0 or to in size or to >= 0x10000000 for _, _, to in slots) and any(to in size for _, _, to in slots)


def touched(code, how=None):
    """data addresses in a function, from the constants it builds; how: gets address -> the kinds of access"""
    reg, out = {}, set()
    for (w,) in struct.iter_unpack(">I", code):
        op, d, a, v = w >> 26, w >> 21 & 31, w >> 16 & 31, (w & 0xFFFF) - ((w & 0x8000) << 1)
        if op == 15 and (a == 0 or a in reg or 0x1000 <= v < 0x1020):  # the last: a table's address plus an index
            reg[d] = (reg.get(a, 0) if a else 0) + (v << 16) & 0xFFFFFFFF
            continue
        if a in reg and (a or op == 12) and (op in (12, 14) or 32 <= op <= 55):  # addic really adds r0
            at = reg[a] + v & 0xFFFFFFFF
            if at >= 0x03000000:
                out.add(at)
                if how is not None:  # as wide as it is read or written; an update form counts as the plain one
                    how[at].add("addr" if op in (12, 14) else op & ~1 if op < 48 else op & ~1)
            if op in (12, 14) or op < 48 and op & 1 and op != 47 and op != 46:
                reg[d if op in (12, 14) else a] = at
                if op in (12, 14):
                    continue
        if op == 18 and w & 1:
            for r in (0, *range(3, 13)):
                reg.pop(r, None)
        elif op == 31 and w >> 1 & 1023 == 444 and d == w >> 11 & 31 and d in reg:
            reg[a] = reg[d]
        elif op in (31, 20, 21, 24, 25, 26, 27, 28, 29):
            reg.pop(a, None)
            if op == 31:
                reg.pop(d, None)
        elif op in (7, 8, 14, 15, 32, 33, 34, 35, 40, 41, 42, 43):
            reg.pop(d, None)
    return out


class Unit:
    wide = False  # the second pass, see engine.cpp

    def __init__(self, path, known, extra=()):
        self.path = path
        self.out, self.obj, self.sigs = compile_unit(path, extra)
        self.code, self.data, self.local = known
        self.bind = {}  # learned while checking
        self.tabled = set()  # named by a class's table
        self.wrong = set()  # names that turned out to be something else's here
        self.own, self.guests = {f[0] for f in self.obj.functions()}, {}
        self.named = {a: n for n, a in self.code.items()}
        mine = {f[0] for f in self.obj.functions()}
        self.likely = {a: n for (p, n), a in HINTS.items() if p == path and n in mine}
        self.known = {a for n, a in self.data.items() if not n.startswith('_ZTV')}  # taken by variables all files share
        # tables of classes that are whole in a header: the original has a copy in every file
        self.copies = {x[0] for x in self.obj.symbols if x[0].startswith("_ZTV") and 0 < x[1] < 0xFF00 and x[5] == 2}
        self.copies |= {x[0] for x in self.obj.symbols if x[0] in TWINS and 0 < x[1] < 0xFF00}  # each file has a different one by this name
        self.shared = {x[0] for x in self.obj.symbols if x[5] != 0 and x[4] in (0, 1)} - self.copies  # variables other files see too

    def built_in(self, results):
        """ours calls itself by another name: the callee is what is there, and ours is built into its callers"""
        found = False
        for n, (state, text, _) in list(results.items()):
            m = re.search(r"ours to ([0-9A-F]{8})", text) if state == "DIFF" and re.search("[CD][12]E", n) else None
            at = int(m[1], 16) if m else 0
            if at and at == self.address(n) and any(x == at and q not in (n, pair(n)) for q, x in self.where.items()):
                for x in (n, pair(n)):
                    self.wrong.add(x)
                    self.bind.pop(x, None)
                    results.pop(x, None)
                found = True
        return found

    def really_derived(self, results):
        """a constructor that sets the table of a class derived from ours is that class's, with ours built in"""
        out = {}
        for n, (state, text, _) in list(results.items()):
            k = re.match(r"_ZN(\w+?)([CD])2E", n)
            m = re.search(r"memory [0-9A-F]{8} is (1[0-9A-F]{7}), ours ([0-9A-F]{8})", text) if k and state == "DIFF" else None
            more = k and k[2] == "C" and state == "DIFF" and re.search(r"goes to 0[23]\w+ .*ours to 00000000", text)  # it goes on after ours
            if n not in self.mine or not more and (not m or int(m[2], 16) != self.where.get("_ZTV" + k[1])):
                continue
            sec = {q: s for q, s, *_ in self.obj.functions()}
            up = [q for q in self.mine if re.match(rf"_ZN\w+?{k[2]}2E", q) and q != n and any(
                self.obj.symbols[sym][0].replace(k[2] + "1E", k[2] + "2E") == n for _, _, sym, _ in self.obj.relocs.get(sec[q], ()))]
            if len(up) != 1 or self.address(up[0]):
                continue
            a = self.address(n)
            for x in (n, n.replace(k[2] + "2E", k[2] + "1E")):
                results.pop(x, None)
                self.wrong.add(x)
                self.bind.pop(x, None)
            for x in (up[0], up[0].replace(k[2] + "2E", k[2] + "1E")):
                out[x] = a
        return out

    def address(self, name):
        if name in self.wrong:
            return None
        for at in (self.bind.get(name), self.local.get((self.path, name)),
                   None if name in self.copies else self.code.get(name) or self.data.get(name)):
            if at:
                return at
        if name.endswith("D0Ev") and all(x[0] != name or not x[1] for x in self.obj.symbols if x):  # "delete" of a class without virtual functions: one call
            return self.address(name[:-4] + "D1Ev") or self.address(name[:-4] + "D2Ev")
        return None

    def adopt(self, name):
        """take in a function of another file, with its data: the original has it built into its caller"""
        if name not in HOMES:
            return False
        g, o = Obj(HOMES[name]), self.obj
        index = {}
        for i, x in enumerate(o.symbols):
            if x[0] and x[5] and x[0] not in index:
                index[x[0]] = i
        places, symbols = {}, {}

        def section(s):
            if s not in places:
                places[s] = len(o.data)
                o.names.append(g.names[s])
                o.flags.append(g.flags[s])
                o.align.append(g.align[s])
                o.size.append(g.size[s])
                o.data.append(g.data[s])
                if s in g.relocs:
                    o.relocs[places[s]] = [(off, t, symbol(k), add) for off, t, k, add in g.relocs[s]]
            return places[s]

        def symbol(k):
            if k not in symbols:
                n, s, v, z, kind, bind = g.symbols[k]
                if n and bind and n in index:
                    symbols[k] = index[n]
                else:
                    symbols[k] = len(o.symbols)
                    o.symbols.append(None)
                    if 0 < s < 0xFF00 and not (kind == 2 and bind):
                        x = n, section(s), v, z, kind, bind
                    else:  # a function of its own: taken in when it turns out to be needed
                        x = n, s if s >= 0xFF00 else 0, v if s >= 0xFF00 else 0, z, kind, bind
                    o.symbols[symbols[k]] = x
            return symbols[k]
        n, s, v, z, kind, bind = next(x for x in g.symbols if x[0] == name and 0 < x[1] < 0xFF00)
        at = index.get(name)
        if at is None or 0 < o.symbols[at][1] < 0xFF00:
            return False
        o.symbols[at] = n, section(s), v, z, kind, bind
        self.guests[name] = z
        return True

    def link(self):
        o = self.obj
        self.base, self.gaps, at = {}, [], OURS + 0x100  # nothing at the round address: inputs hit it by chance
        for i, fl in enumerate(o.flags):
            if fl & 2 and o.size[i]:
                at = (at + max(4, o.align[i]) - 1) & -max(4, o.align[i])
                self.base[i] = at
                at += o.size[i]
                if not fl & 4:  # room behind each table, to notice reads past its end
                    self.gaps.append((at, at + 0x800))
                    at += 0x800
        self.fake, self.where = {}, {}
        value = []
        for n, s, v, z, kind, _ in o.symbols:
            a = self.address(n) if n else None
            if a and kind != 3:
                value.append(a)
            elif 0 < s < 0xFF00:
                value.append(self.base.get(s, 0) + v)
            elif s == 0xFFF1:
                value.append(v)
            else:
                call = n in self.sigs or n in RUNTIME
                a = (UNKNOWN_CODE + 16 * len(self.fake)) if call else UNKNOWN_DATA + 0x20000 * len(self.fake)
                self.fake[n] = a
                value.append(a)
            if n:
                self.where[n] = value[-1]
        image = bytearray(at - OURS)
        for i, b in self.base.items():
            image[b - OURS:b - OURS + len(o.data[i])] = o.data[i]
        for i, rel in o.relocs.items():
            if i not in self.base:
                continue
            for off, t, sym, add in rel:
                p = self.base[i] + off
                v = value[sym] + add
                if t == 1 and o.names[i] == ".rodata." + o.symbols[sym][0]:  # the jump table of a large switch: into our own code
                    v = self.base[o.symbols[sym][1]] + o.symbols[sym][2] + add
                q = p - OURS
                if t == 1:
                    image[q:q + 4] = (v & 0xFFFFFFFF).to_bytes(4, "big")
                elif t in (4, 5, 6):
                    v = {4: v, 5: v >> 16, 6: (v + 0x8000) >> 16}[t] & 0xFFFF
                    image[q:q + 2] = v.to_bytes(2, "big")
                elif t in (10, 18):
                    w = int.from_bytes(image[q:q + 4], "big") & 0xFC000003 | (v - p) & 0x03FFFFFC
                    image[q:q + 4] = w.to_bytes(4, "big")
                elif t == 26:
                    image[q:q + 4] = ((v - p) & 0xFFFFFFFF).to_bytes(4, "big")
                else:
                    raise SystemExit(f"relocation type {t} in {self.path}")
        self.image = self.still = bytes(image)
        self.mine = {n: (self.base[s] + v, z) for n, s, v, z, _ in o.functions()}
        self.begin()

    def begin(self):
        """our data as it is when the program has started: the original's compiler fills more of it then than ours"""
        todo = [f"start {a:X}" for n, (a, _) in self.mine.items() if n.startswith("_GLOBAL__")]
        if not todo:
            return
        open(self.out + ".begin.img", "wb").write(self.image)
        lines = IMAGES() + [f"image {OURS:X} 0 {self.out}.begin.img"] + [f"size {a:X} {n:X}" for a, n in SIZE.items()]
        lines += [f"local {a:X} {z:X}" for a, z in self.mine.values()] + [f"builtin {a:X} {n}" for n, a in BUILTINS.items()]
        lines += [f"builtin {self.where[n]:X} {n}" for n in RUNTIME if n in self.where]
        image = bytearray(self.image)
        for a, v in started(self.out + ".begin", lines + todo):
            if 0 <= a - OURS < len(image):
                image[a - OURS] = v
        self.image = bytes(image)

    def job(self, size, only, runs, verbose, builtins):
        lines = [f"runs {runs}", "helper %X %X" % HELPERS] + (["verbose"] if verbose else []) + (["wide"] if self.wide else [])
        lines += IMAGES() + [f"begun {0x100D3B00 + 375456:X} {os.path.join(WORK, 'bss.bin')} {os.path.join(WORK, 'mask.bin')}", f"marks {os.path.join(WORK, 'marks.txt')}"]
        if "_Z24fopAcM_getProcNameStringPK10fopAc_ac_c" in self.code:  # only makes text for messages
            lines.append(f"builtin {self.code['_Z24fopAcM_getProcNameStringPK10fopAc_ac_c']:X} OSReport")
        lines += [f"builtin {x} OSReport" for x in ("2B9DB5C", "2BEA8D0", "2C3F2FC", "2AF437C", "2AF4460", "2AF42A8", "2C3C924")]  # JUTReport, what turns its text into Unicode, printf, OSReport_Error, _Warning, _FatalError, the list of what to destroy at the end of the program
        lines += ["alias 2C36860 2C36F1C", "alias 2C37BDC 2C36518"]  # PSMTXConcat and PSVECCrossProduct: the library has two of each
        own = {self.address(n) for n in self.mine}
        jumps = {a: b for a, b in JUMPS.items() if a not in own and b not in own}
        lines += [f"alias {a:X} {b:X}" for a, b in jumps.items()]
        open(self.out + ".img", "wb").write(self.image)
        ro = 1
        lines.append(f"image {OURS:X} {ro} {self.out}.img")
        lines.append(f"first {0x100D3B00:X} {os.path.join(WORK, 'first.bin')}")
        for n, s, v, z, kind, _ in self.obj.symbols:  # variables of ours that have their value without the start-up function
            at = self.where.get(n, 0)
            if kind == 1 and z and s in self.base and 0x100D3B00 <= at < 0x10300000 and n not in self.obj.filled and any(q.startswith("_GLOBAL__") for q in self.mine):
                o = self.base[s] + v - OURS
                lines.append(f"plain {at:X} {self.still[o:o + z].hex()}")
        lines += [f"size {a:X} {n:X}" for a, n in size.items()]
        lines += [f"builtin {a:X} {n}" for n, a in builtins.items()]
        if "PSMTXCopy" in self.code:
            lines.append(f"builtin {self.code['PSMTXCopy']:X} PSMTXCopy")
            lines.append("builtin 2C3682C PSMTXCopy")  # the library has a second one
        lines += [f"inline {x:X}" for x in INLINE]
        # a function without a name that only one of ours calls is a part of it: the original's compiler did not build it in
        whole = {self.address(n) for n in self.mine}
        for a, by in ONLY_CALLER.items():
            n, top = self.named.get(a), by
            for _ in range(8):  # a part of a part
                if top in whole or top not in ONLY_CALLER or self.address(self.named.get(top, "")) == top:
                    break
                top = ONLY_CALLER[top]
            if top in whole and a not in whole and (n is None or self.address(n) != a):
                lines += [f"inline {a:X}", f"single {a:X} {by:X}"]
        lines += [f"never {self.where[n]:X}" for n in NEVER if n in self.where]
        lines += [f"dtor {a:X}" for n, a in self.where.items() if re.search("D[12]Ev$", n) and a < OURS]
        for n in RUNTIME:
            if n in self.where:
                lines.append(f"builtin {self.where[n]:X} {n}")
        for n, (kinds, ret, size_, g, f, outs, less) in self.sigs.items():
            if n in self.where and n not in RUNTIME:
                back = 5 if ret == "v" and re.search(r"C[12]E", n) else 6 if ret == "v" and jumps.get(self.where[n], self.where[n]) in KEEPS else 1 if ret == "v" else 2 if ret == "f" else 4 if size_ == 8 or size_ > 104 else 3
                at = jumps.get(self.where[n], self.where[n])
                uses, slot = USES.get(at, 0xFFFF), 0
                for x in kinds:  # a 64-bit argument starts at an odd register: the one before it holds nothing
                    if x == "l" and slot & 1:
                        uses, slot = uses & ~(1 << slot), slot + 1
                    slot += {"l": 2, "f": 0, "d": 0}.get(x, 1)
                if "panic" in n or n == "OSPanic":  # its texts name the source file, with the path of whoever built it
                    g = f = uses = 0
                lines.append(f"sig {at:X} {g} {f} {less} {back} {uses} " + " ".join(f"{r} {z}" for r, z in outs if z))
        exact, told = {}, {jumps.get(self.where[n], self.where[n]) for n in self.sigs if n in self.where}
        limit = most_arguments({**self.code, **self.where}, exact)
        exact.update((a, (FIXED[n], 0, 0xFFFF)) for n, a in {**IMPORTS, **self.code, **self.where}.items() if n in FIXED and a < OURS)
        lines += [f"sig {jumps.get(a, a):X} {g} {f} 0 0 {USES.get(a, 0xFFFF) & m}" for a, (g, f, m) in exact.items() if jumps.get(a, a) not in told]
        lines += [f"reads {x:X} {m & limit.get(x, 0xFFFF):X}" for x, m in USES.items()]
        # functions without arguments: whatever lies in the registers does not count
        lines += [f"sig {jumps.get(a, a):X} 0 0 0 0 0" for n, a in {**self.code, **self.where}.items() if n not in self.sigs and a < OURS and (plain_name(n) or n in NO_ARGUMENTS)]
        lines += [f"keeps {x:X}" for x in sorted(KEEPS)]
        lines += ["writes " + x for x in WRITES]
        lines += [f"gap {x:X} {y:X}" for x, y in self.gaps]
        lines += [f"fixed {x:X} {self.obj.size[i]:X}" for i, x in self.base.items() if not self.obj.flags[i] & 1]  # what cannot be written to
        lines += [f"object {self.base[q] + v:X} {z:X}" for n, q, v, z, kind, _ in self.obj.symbols if kind == 1 and z and q in self.base]
        todo = []
        for n, (at, z) in self.mine.items():
            if any(x in n and n.replace(x, y) in self.mine for x, y in (("C1E", "C2E"), ("D1E", "D2E"))):
                continue  # the same function under its second name
            a = self.address(n)
            if not a or a not in size:
                lines.append(f"local {at:X} {z:X}")
            elif n not in self.own:
                lines.append(f"local {at:X} {z:X}")
            elif only is None or n in only:
                kinds, ret, rs, *_ = self.sigs.get(n, ("", "v", 4))
                todo.append(n)
                lines.append(f"fn {n} {a:X} {size[a]:X} {at:X} {z:X} {kinds or '-'} {ret} {rs}")
                if n in self.obj.frames:
                    lines.append(f"frame {at:X} " + " ".join(f"{x:X} {y:X}" for x, y in self.obj.frames[n]))
                for words in scenes.scenes(n):  # inputs that random numbers never form
                    lines.append(f"scene {a:X} " + " ".join(f"{k:X} {v:X}" for k, v in words.items()))
        open(self.out + ".job", "w").write("\n".join(lines) + "\n")
        return todo

    def proved(self, results):
        """names an equal function proves: its own, and those of the functions it calls"""
        out = []
        for n, (state, text, _) in results.items():
            m = re.search(r"original=(\d+)/(\d+) ours=(\d+)/(\d+)", text)
            if state != "SAME" or not m or m[1] != m[2] or m[3] != m[4] or " weak" in text or " order=" in text:
                continue
            sec, v, z = next((s, v, z) for q, s, v, z, _ in self.obj.functions() if q == n)
            if int(m[2]) >= 12:
                out.append((n, self.address(n), int(m[2])))
            for off, t, sym, _ in self.obj.relocs.get(sec, ()):
                q = self.obj.symbols[sym][0]
                if t in (10, 18) and v <= off < v + z and q in self.where and self.where[q] not in self.fake.values() \
                        and not OURS <= self.where[q] < UNKNOWN_DATA:
                    out.append((q, self.where[q], 0))
        return out

    def place_objects(self, taken):
        """a variable of a class with virtual functions, if the original has only one object of the class once the program has started"""
        out, classes = {}, {self.where[n]: re.sub(r"^\d+", "", n[4:]) for n in self.where if re.match(r"_ZTV\d+\w+$", n)}
        for n, s, v, z, kind, _ in self.obj.symbols:
            if not n or kind != 1 or not z or s not in self.base or not self.obj.flags[s] & 1 or n.startswith("_ZTV") or n in self.bind or self.address(n):
                continue
            o = self.base[s] + v - OURS
            has = [(k, classes[w]) for k in range(0, z & ~3, 4) if (w := int.from_bytes(self.image[o + k:o + k + 4], "big")) in classes]
            for k, name in has:
                at = objects_of().get(name, ())
                if len(at) == 1 and [c for _, c in has].count(name) == 1 and at[0] - k not in taken and at[0] - k not in self.known:
                    out[n] = at[0] - k
                    taken.add(at[0] - k)
                    break
        return out

    def place_contents(self, taken):
        """a variable that holds after the start what only one place near those of the start-up function holds; asked when nothing else helps"""
        out = {}
        start = next((self.address(n) for n in self.mine if n.startswith("_GLOBAL__")), None)
        near = [x for x in touched(TEXT.get(start, SIZE[start]), collections.defaultdict(set)) if 0x100D3B00 <= x < 0x10300000] if start in SIZE else ()
        if not near:
            return out
        known = self.known | taken | {a for n in self.where if (a := self.address(n))}
        placed = [(a, a + z) for n, s, v, z, kind, _ in self.obj.symbols if n and kind == 1 and z and (a := self.address(n))]
        for n, s, v, z, kind, _ in self.obj.symbols:
            if not n or kind != 1 or z < 4 or s not in self.base or n.startswith("_ZTV") or n in self.bind or self.address(n):
                continue
            o = self.base[s] + v - OURS
            mine = struct.unpack(f">{z // 4}I", self.image[o:o + (z & ~3)])
            if sum(1 for w in mine if w and not OURS <= w < UNKNOWN_DATA + 0x4000000) == 0:
                continue
            fits, fixed = [], not self.obj.flags[s] & 1  # a constant of ours has its value in the file, not only after the start
            for lo in {x & ~0x3FF for x in near}:
                for at in range(max(0x100D3B00, lo - 0x800), lo + 0x800, 4):
                    b = DATA.get(at, z & ~3, "data") or not fixed and DATA.get(at, z & ~3, "bss")
                    if b and all(w == q or OURS <= w < UNKNOWN_DATA + 0x4000000 and 0x02000000 <= q < 0x10300000 for w, q in zip(mine, struct.unpack(f">{z // 4}I", b))):
                        fits.append(at)
            fits = [x for x in fits if not any(lo < x + z and x < hi for lo, hi in placed)]
            if len(set(fits)) == 1 and fits[0] not in known:
                out[n] = fits[0]
                known.add(fits[0])
                placed.append((fits[0], fits[0] + z))
        return out

    def place_data(self, size, taken):
        """where the original keeps our file's data: both sides of a pair touch the same offsets of it"""
        spots = sorted((self.base[s] + v if s in self.base else 0, z, n, s) for n, s, v, z, kind, _ in self.obj.symbols
                       if n and kind == 1 and z and s in self.base and n not in self.bind and not self.address(n))
        starts, votes, pairs = [x[0] for x in spots], collections.defaultdict(lambda: collections.defaultdict(set)), []
        for f, (at, z) in self.mine.items():
            a = self.address(f)
            if not a or a not in size:
                continue
            kinds, own = collections.defaultdict(set), collections.defaultdict(set)
            theirs = [x for x in touched(TEXT.get(a, size[a]), kinds) if x >= 0x10000000]
            pairs.append((f, kinds, own))
            for x in touched(self.image[at - OURS:at - OURS + z], own):
                i = bisect.bisect_right(starts, x) - 1
                if i >= 0 and x < spots[i][0] + spots[i][1]:
                    for y in theirs:
                        votes[i][y - x + spots[i][0]].add((f, x))
        out = {}
        for i, v in votes.items():
            at, z, n, s = spots[i]
            v = {q: w for q, w in v.items() if q not in self.known}
            if not v:
                continue
            if self.obj.data[s] and not n.startswith("_ZTV"):  # its contents rule out most, and may single out one
                v = {q: w for q, w in v.items() if self.like(q, at, z)}
                told = {q: self.evidence(q, at, z) for q in v if q not in taken}
                sure = [q for q, k in told.items() if k >= 2]
                if len(sure) == 1:
                    out[n] = sure[0]
                    taken.add(sure[0])
                    continue
            if n.startswith("_ZTV"):
                v = {q: w for q, w in v.items() if is_table(q, z, size) and self.shape(q, n)}
            top = sorted(((len(w), a) for a, w in v.items()), reverse=True)
            if not top or top[0][0] < 2 or len(top) > 1 and top[1][0] * 1.5 > top[0][0] or top[0][1] in taken:
                continue
            out[n] = top[0][1]
            taken.add(top[0][1])
        return out or self.place_alone(spots, starts, pairs, taken)

    def follow_pointers(self, size, taken):
        """what a placed table points to: the original's own pointers say where it is"""
        found, bad = {}, set()
        sizes = {n: (s, v, z, kind) for n, s, v, z, kind, _ in self.obj.symbols if n and kind in (1, 2) and s in self.base}
        for n, (s, v, z, kind) in sizes.items():
            at = self.address(n)
            if kind != 1 or not at or not self.obj.data[s] or not self.obj.relocs.get(s) or DATA.get(at, z) is None \
                    or not self.like(at, self.base[s] + v, z):
                continue
            for off, t, sym, add in self.obj.relocs[s]:
                m = self.obj.symbols[sym][0]
                if t != 1 or add or not m or not v <= off < v + z or self.address(m):
                    continue
                to = int.from_bytes(DATA.get(at + off - v, 4), "big")
                if m in sizes and sizes[m][3] == 1:
                    ok = 0x10000000 <= to < 0x10300000 and (m.startswith("_ZTV") and is_table(to, sizes[m][2], size) and self.shape(to, m) or self.like(to, self.base[sizes[m][0]] + sizes[m][1], sizes[m][2]))
                elif m in self.sigs or m in self.mine:
                    y = self.mine[m][1] if m in self.mine else SIZES.get(m, size.get(to, 0))
                    ok = to in size and self.named.get(to, m) == m and \
                        not (abs(y - size[to]) > 64 and max(y, size[to]) > 3 * min(y, size[to]))
                else:
                    ok = 0x10000000 <= to < 0x10300000
                if not ok or to == PURE or to in taken or found.setdefault(m, to) != to:
                    bad.add(m)
        out = {}
        for m, to in found.items():
            if m not in bad and to not in out.values():
                out[m] = to
        return out or self.from_tables(size)

    def from_tables(self, size):
        """a class's table names its functions better than the matcher does"""
        out = {}
        for n, s, v, z, kind, _ in self.obj.symbols:
            at = self.address(n) if n.startswith("_ZTV") and kind == 1 and s in self.base else None
            if not at or DATA.get(at, z) is None:
                continue
            slots = [(self.obj.symbols[sym][0], int.from_bytes(DATA.get(at + off - v, 4), "big"))
                     for off, t, sym, add in self.obj.relocs.get(s, ()) if t == 1 and v <= off < v + z]
            slots = [(m, to) for m, to in slots if m in self.mine and to in size]
            if any(to == PURE for _, to in slots):  # the table of a base class
                continue
            good = sum(self.address(m) == to for m, to in slots)
            against = sum(self.address(m) not in (None, to) and not re.search(r"D[12]E", m) for m, to in slots)
            if not good or against and (good < 2 or good < against):
                continue
            for m, to in slots:
                y, now = self.mine[m][1], self.address(m)
                if now == to or m in self.tabled or m in self.wrong or \
                        self.code.get(m) and (m in PINNED or not re.search(r"D[12]E", m)) or self.named.get(to, m) != m:
                    continue
                if abs(y - size[to]) > 64 and max(y, size[to]) > 3 * min(y, size[to]):
                    continue
                if now and not re.search(r"[CD][12]E", m):
                    continue
                out[m] = to
        for m, to in list(out.items()):  # who had the address before
            for q in self.mine:
                if q != m and q not in out and self.address(q) == to and pair(q) != m:
                    self.wrong.add(q)
                    self.bind.pop(q, None)
            out[pair(m)] = to
        self.tabled.update(out)
        return out

    def place_alone(self, spots, starts, pairs, taken):
        """variables that are the only one used in their way by a function, on both sides"""
        known = {a for a in self.where.values() if a >= 0x10000000} | taken
        votes = collections.defaultdict(collections.Counter)

        def kind(k):  # a constant of 4 bytes may be stored from either kind of register
            return tuple(sorted({str({48: 32, 52: 36}.get(x, x)) for x in k} - ({"addr"} if len(k) > 1 else set())))
        for f, theirs, own in pairs:
            left, right = collections.defaultdict(list), collections.defaultdict(list)
            for x, k in own.items():
                i = bisect.bisect_right(starts, x) - 1
                if i >= 0 and x < spots[i][0] + spots[i][1]:
                    left[kind(k), bool(self.obj.flags[spots[i][3]] & 1)].append((i, x - spots[i][0]))
                elif x < 0x10000000 and x >= OURS:
                    q = next((q for q, b in self.base.items() if b <= x < b + self.obj.size[q]), None)
                    left[kind(k), q is None or bool(self.obj.flags[q] & 1)].append((None, 0))
            for y, k in theirs.items():
                if y >= 0x100D3B00 and y not in known and y not in own:
                    right[kind(k), True].append(y)
            for k, l in left.items():
                if len(l) == 1 and len(right[k]) == 1 and l[0][0] is not None:
                    votes[l[0][0]][right[k][0] - l[0][1]] += 1
            guards = [i for (k, _), l in left.items() if "32" in k for i, o in l if i is not None and spots[i][2].startswith("_ZGV")]
            if len(set(guards)) == 1:
                near = [y for (k, _), l in right.items() if k == ("32", "36") for y in l]
                if len(near) == 1:
                    votes[guards[0]][near[0]] += 1
        out = {}
        for i, v in votes.items():
            at, z, n, s = spots[i]
            a, k = v.most_common(1)[0]
            if k * 2 <= sum(v.values()) or a in taken or n.startswith("_ZTV") or sum(a in w for w in votes.values()) > 1 or not self.like(a, at, z):
                continue
            out[n] = a
            taken.add(a)
        return out

    def shape(self, a, n):
        """does the table at a have functions where ours has, each adding the same to "this"? (ours has thunks for that)"""
        s, v, z = next((s, v, z) for m, s, v, z, *_ in self.obj.symbols if m == n)
        raw, ours = DATA.get(a, z), {}
        for off, t, sym, _ in self.obj.relocs.get(s, ()):
            k = re.match(r"_ZThn(\d+)_", self.obj.symbols[sym][0])
            if t == 1 and v <= off < v + z:
                ours[(off - v) // 8] = -int(k[1]) if k else 0
        return raw is not None and all(struct.unpack_from(">h", raw, 8 * i)[0] == k for i, k in ours.items())

    def like(self, a, b, z):
        """is our initialised data the same as the original's, apart from addresses?"""
        raw, own = DATA.get(a, z), self.image[b - OURS:b - OURS + z]
        if raw is None:
            raw = DATA.get(a, z, "bss")  # what the original puts there when it starts
            if raw is None or not any(raw):
                return 0x10100000 <= a < 0x10300000
        for k in range(0, z - z % 4, 4):
            x, y = int.from_bytes(raw[k:k + 4], "big"), int.from_bytes(own[k:k + 4], "big")
            if x != y and not (0x02000000 <= x < 0x10300000 and OURS <= y < 0x10300000):
                return False
        return raw[z - z % 4:] == own[z - z % 4:]

    def evidence(self, a, b, z):
        """how many words of our data, or strings it points to, are found at the original's address too"""
        raw, own, k = DATA.get(a, z), self.image[b - OURS:b - OURS + z], 0
        if raw is None:
            return 0
        functions = {self.address(n): at for n, (at, _) in self.mine.items() if self.address(n)}
        for i in range(0, z - 3, 4):
            x, y = int.from_bytes(raw[i:i + 4], "big"), int.from_bytes(own[i:i + 4], "big")
            if x == y:
                k += x not in (0, 1, 0xFFFFFFFF)
            elif OURS <= y < UNKNOWN_CODE:
                p, q = DATA.get(x, 64), self.image[y - OURS:y - OURS + 64]
                if p and len(p.split(b"\0")[0]) > 1 and p.split(b"\0")[0] == q.split(b"\0")[0]:
                    k += 1
            if x in functions:
                k += functions[x] == y
        return k

    def learn(self, text, size, taken):
        """(name, address) when a difference is only that our symbol sits elsewhere than the original's"""
        c = re.search(r"goes to ([0-9A-F]{8}).*ours to ([0-9A-F]{8})", text) or \
            re.search(r"(?: is|struct with|returns) ([0-9A-F]{8})(?: at byte \d+)?, ours ([0-9A-F]{8})", text)
        if not c:
            return None
        if any(f"(from {x:08X}"[:12] in text for x in INLINE):
            return None  # the callee may be a constructor around ours
        a, b = int(c[1], 16), int(c[2], 16)
        w = re.search(r"memory ([0-9A-F]{8}).*; written at ([0-9A-F]{8})", text)
        if w and int(w[1], 16) >= OURS:
            a, b = int(w[2], 16), int(w[1], 16)
            for n, s, v, z, kind, _ in self.obj.symbols:
                if n and kind == 1 and s in self.base and self.base[s] + v <= b < self.base[s] + v + z:
                    a, b = a - (b - self.base[s] - v), self.base[s] + v
        for n, x in self.where.items():  # a class's table: the original has a copy in every file that needs one
            if x == b >= 0x10000000 and n.startswith("_ZTV") and n not in self.bind and n not in self.fake:
                return (n, a) if a != b and a not in taken and twin_tables(a, b, size) else None
        name = next((n for n, x in self.fake.items() if x == b), None)
        if name in self.sigs and name not in self.mine and not name.startswith("_ZTh"):  # of another file: not between ours
            here = [x for (p, _), x in self.local.items() if p == self.path]
            if here and min(here) < a < max(here):
                return None
        if name is None and UNKNOWN_DATA <= b < 0x10000000:  # the inside of a variable of another file
            name, x = next(((n, x) for n, x in self.fake.items() if x >= UNKNOWN_DATA and x < b < x + 0x4000), (None, 0))
            if name is None or name in self.sigs:
                return None
            a -= b - x
            return (name, a) if 0x10000000 <= a < 0x10300000 and a not in taken and a not in self.known else None
        if name is None:
            found = [(n, z, kind) for n, s, v, z, kind, _ in self.obj.symbols if n and s in self.base and self.base[s] + v == b
                     and kind in (1, 2)]
            if not found:  # the table of a second base class is further on in the same variable
                inside = [(n, z, kind, b - self.base[s] - v) for n, s, v, z, kind, _ in self.obj.symbols
                          if n.startswith("_ZTV") and s in self.base and self.base[s] + v < b < self.base[s] + v + z]
                if len(inside) == 1:
                    found, a = [inside[0][:3]], a - inside[0][3]
            if len(found) != 1:
                return None
            name, z, kind = found[0]
            if name.startswith("_ZTV"):
                return (name, a) if 0x10000000 <= a < 0x10300000 and a not in taken and a not in self.known and is_table(a, z, size) and self.shape(a, name) else None
            if kind == 1:  # data: ours must hold the same, apart from addresses
                if not 1 <= z <= 0x4000 or not self.like(a, b, z):
                    return None
                return (name, a) if a not in taken else None
        if name in self.fake and name not in self.sigs:  # a variable of another file
            return (name, a) if 0x10000000 <= a < 0x10300000 and a not in taken else None
        if name not in self.sigs or a not in size or a in taken:
            return None
        z = self.mine[name][1] if name in self.mine else SIZES.get(name, size[a])
        if abs(z - size[a]) > 64 and max(z, size[a]) > 3 * min(z, size[a]):  # surely another function
            return None
        if self.named.get(a, name) != name:  # known as something else: the original just has our function built in
            return None
        likely = self.likely.get(a)  # as before, less surely: the matcher's guess, if its size fits better
        if likely and likely != name and abs(self.mine[likely][1] - size[a]) <= abs(z - size[a]):
            return None
        return name, a

    def check(self, size, builtins, only=None, runs=200, verbose=False):
        results, hinted, quick = {}, False, True  # quick: a few runs are enough to see where things are
        for _ in range(40):
            self.link()
            for _ in range(30):  # each one placed makes others unmistakable
                placed = self.place_objects(set(self.bind.values())) or self.place_data(size, set(self.bind.values())) or self.follow_pointers(size, set(self.bind.values())) \
                    or self.place_contents(set(self.bind.values()))
                if not placed:
                    break
                self.bind.update(placed)
                self.link()
            todo = self.job(size, only, min(runs, 12) if quick else runs, verbose, builtins)
            while True:
                try:
                    r = subprocess.run([ENGINE, self.out + ".job"], capture_output=True, text=True, timeout=1800)
                    break
                except subprocess.TimeoutExpired:  # long loops: fewer runs are better than no result
                    if runs <= 5:
                        raise
                    runs = max(5, runs // 4)
                    todo = self.job(size, only, runs, verbose, builtins)
            if r.returncode:
                raise SystemExit(f"the engine stopped ({r.returncode}) in {self.path}: {r.stdout[-300:]}")
            taken, learned, text, last, done, votes, guesses = \
                set(self.bind.values()), {}, None, None, False, collections.Counter(), collections.Counter()
            if os.environ.get("FLOWLOG") and r.stderr:  # with FLOW=1: see docs/verification.md
                with open(os.environ["FLOWLOG"], "a") as log:
                    log.write("".join(f"{self.path} {x}\n" for x in r.stderr.splitlines()))
            for x in r.stdout.splitlines():
                m = re.match(r"(SAME|DIFF|NORUN) (\S+) ?(.*)", x)
                if m:
                    results[m[2]] = [m[1], m[3], []]
                    text, done = results[m[2]][2], False
                    last = self.learn(x, size, taken) if m[1] == "DIFF" else None
                    if last:
                        votes[last] += 1
                elif x.startswith("FIRST "):  # before a callee was run in place of being called
                    pair = self.learn(x, size, taken)
                    if pair:
                        (guesses if done else votes)[pair] += 1
                    if last:  # what came after may only follow from that
                        votes[last] -= 1
                        guesses[last] += 1
                    done, last = True, None
                elif text is not None:
                    text.append(x)
            if self.built_in(results):
                continue
            moved = self.really_derived(results)
            if moved:
                learned.update(moved)
                self.bind.update(moved)
                continue
            # a small variable holds too little to tell it apart: two functions must agree
            few = {n for n, _, _, z, kind, _ in self.obj.symbols if kind == 1 and z < 4}
            for counted in (votes, guesses):
                for (n, a), k in counted.most_common():
                    if k > (n in few) and n not in learned and a not in taken and not (counted is guesses and votes[n, a] > 0):
                        learned[n] = a
                        taken.add(a)
                if learned:
                    break
            if not learned and len(self.guests) < 60:
                last = [v[1] for v in results.values() if v[0] == "DIFF"]
                wanted = {int(m[1], 16) for x in last for m in [re.search(r"ours to (038[0-9A-F]{5})", x)] if m}
                names = [n for n, a in self.fake.items() if a in wanted and n not in NEVER and n not in RUNTIME and SIZES.get(n, 0xFFFF) <= 0x800]
                if any([self.adopt(n) for n in names]):
                    continue
            if not learned and quick:
                quick = False
                continue
            if not learned:
                if hinted:
                    break
                hinted = True
                used = {self.address(n) for n in self.mine} | taken
                learned = {n: HINTS[self.path, n] for n in self.mine if not self.address(n)
                           and HINTS.get((self.path, n)) and HINTS[self.path, n] not in used}
                if not learned:
                    break
            self.bind.update(learned)
            quick = True  # the long runs only once everything is in place
        rev = {a: n for n, a in self.where.items() if a > 0xFFFF}
        for k, v in results.items():
            v[1] = re.sub(r"\b([0-9A-F]{8})\b", lambda q: f"{q[1]}<{rev[int(q[1], 16)]}>" if int(q[1], 16) in rev else q[1], v[1])
        return results, todo


def IMAGES():
    return [f"image {a} {c} {os.path.join(WORK, p + '.bin')}" for a, c, p in
            (("02000020", 1, "text"), ("10000000", 1, "rodata"), ("100D3B00", 0, "data"))]


def started(out, lines):
    """(address, byte) of all that the startup functions in lines write"""
    open(out, "w").write("\n".join(lines) + "\n")
    r = subprocess.run([ENGINE, out], capture_output=True, text=True, check=True).stdout
    return [(int(x[:8], 16), int(x[9:], 16)) for x in r.splitlines() if not x.startswith("FAULT")]


def startup(rpx, size, builtins):
    """The original's data once the functions that run before main have run: constants such as cXyz are made there."""
    ro = rpx.by_name[".rodata"]
    # the table of these functions is the last thing in .rodata, with a zero at its end
    end = len(ro.data)
    word = lambda i: int.from_bytes(ro.data[i:i + 4], "big")
    while word(end - 4) not in size:
        end -= 4
    at = end
    while word(at - 4) in size:
        at -= 4
    lines = IMAGES() + [f"size {a:X} {n:X}" for a, n in size.items()] + [f"builtin {a:X} {n}" for n, a in builtins.items()]
    lines.append("helper %X %X" % HELPERS)
    todo = [f"start {word(i):X}" for i in range(at, end, 4)]
    base, data = 0x100D3B00, rpx.by_name[".data"].data
    image = bytearray(data) + bytes(0x10300000 - base - len(data))
    mask = bytearray(len(image))
    for a, v in started(os.path.join(WORK, "startup"), lines + todo):
        if base <= a < 0x10300000:
            image[a - base], mask[a - base] = v, 1
    for p, d in (("data", image[:len(data)]), ("bss", image[len(data):]), ("mask", mask[len(data):])):
        open(os.path.join(WORK, p + ".new"), "wb").write(d)
        os.replace(os.path.join(WORK, p + ".new"), os.path.join(WORK, p + ".bin"))


def only_callers(rpx, size):
    """[(function, the one function that calls it)]; functions with their address in a table are left out"""
    starts, callers, text = sorted(size), {}, rpx.by_name[".text"]
    for i, (w,) in enumerate(struct.iter_unpack(">I", text.data[:len(text.data) & ~3])):
        if w >> 26 == 18 and not w & 2:
            at = text.addr + 4 * i
            to = at + ((w & 0x3FFFFFC) ^ 0x2000000) - 0x2000000
            by = starts[max(bisect.bisect(starts, at) - 1, 0)]
            if to in size and to != by:
                callers.setdefault(to, set()).add(by)
    for s in (".text", ".rodata", ".data"):
        for _, kind, to, _ in rpx.relocations(s):
            if kind != R_REL24:
                callers.pop(to, None)
    return [(a, *by) for a, by in callers.items() if len(by) == 1]


def prepare():
    os.makedirs(WORK, exist_ok=True)
    global ENGINE
    src = os.path.join(ROOT, "tools", "check", "engine.cpp")
    # named after its source: a run keeps its engine while the source is being changed
    ENGINE = os.path.join(WORK, "engine-" + hashlib.sha1(open(src, "rb").read()).hexdigest()[:10])
    if not os.path.exists(ENGINE):
        new = f"{ENGINE}.new{os.getpid()}"  # several checks may start at once
        subprocess.run(["g++", "-O2", "-std=c++20", src, "-o", new], check=True)
        os.replace(new, ENGINE)
    rpx = Rpx()
    for s in ("text", "rodata", "data"):
        p = os.path.join(WORK, s + ".bin")
        if not os.path.exists(p):
            open(p, "wb").write(rpx.by_name["." + s].data)
    if not os.path.exists(os.path.join(WORK, "first.bin")):  # the data as it is in the file; data.bin gets what the start-up functions write
        open(os.path.join(WORK, "first.bin"), "wb").write(rpx.by_name[".data"].data)
    out = os.path.join(WORK, "marks.txt")
    if not os.path.exists(out):  # every address of data that the program names: a variable ends before the next one
        marks = {t for s in ("text", "rodata", "data") for _, _, t, _ in rpx.relocations("." + s) if 0x10000000 <= t < 0x10300000}
        open(f"{out}.{os.getpid()}", "w").writelines(f"{a:X}\n" for a in sorted(marks))
        os.replace(f"{out}.{os.getpid()}", out)
    size = dict(json.load(open(os.path.join(ROOT, "build", "functions.json"))))
    out = os.path.join(WORK, "homes2.json")
    matched = os.path.join(ROOT, "build", "matches.csv")
    if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(matched):
        found, seen, twins, top = {}, set(), set(), os.path.join(ROOT, "build", "ref", str(refbuild.VERSION))
        for d, _, names in os.walk(top):
            for n in names:
                if n.endswith(".o"):
                    o = Obj(os.path.join(d, n))
                    found.update((x[0], (x[3], os.path.relpath(os.path.join(d, n), ROOT))) for x in o.functions() if x[4])
                    strong = {x[0] for x in o.symbols if x[5] == 1 and 0 < x[1] < 0xFF00 and x[4] in (1, 2)}
                    twins |= strong & seen
                    seen |= strong
        save(out, [found, sorted(twins)])
    found, twins = json.load(open(out))
    TWINS.update(twins)
    out = os.path.join(WORK, "callers.json")
    if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(os.path.join(ROOT, "build", "functions.json")):
        save(out, only_callers(rpx, size))
    ONLY_CALLER.update(json.load(open(out)))
    for n, (z, p) in found.items():
        SIZES[n], HOMES[n] = z, os.path.join(ROOT, p)
    src = os.path.join(ROOT, "tools", "check", "args.cpp")
    out = os.path.join(WORK, "args-" + hashlib.sha1(open(src, "rb").read()).hexdigest()[:10])
    if not os.path.exists(out + ".txt"):
        subprocess.run(["g++", "-O2", "-std=c++20", src, "-o", out], check=True)
        open(out + ".in", "w").writelines(f"{a:X} {z}\n" for a, z in size.items())
        r = subprocess.run([out, os.path.join(WORK, "text.bin"), f"{rpx.by_name['.text'].addr:X}", out + ".in"],
                           capture_output=True, text=True, check=True)
        open(out + ".txt", "w").write(r.stdout)
    text = rpx.by_name[".text"]
    for a, z in size.items():
        w = struct.unpack_from(">I", text.data, a - text.addr)[0] if z == 4 and 0 <= a - text.addr < len(text.data) else 0
        if w >> 26 == 18 and not w & 3 and a + (w & 0x3FFFFFC) - ((w & 0x2000000) << 1) in size:
            JUMPS[a] = a + (w & 0x3FFFFFC) - ((w & 0x2000000) << 1)
    USES.update((int(a, 16), int(m)) for a, m in map(str.split, open(out + ".txt")))
    for a, z in size.items():
        if 4 < z <= 0x100 and 0 <= a - text.addr < len(text.data) and keeps_r3(struct.unpack_from(f">{z // 4}I", text.data, a - text.addr), z):
            KEEPS.add(a)
    IMPORTS.update(rpx.imports())
    src = os.path.join(ROOT, "tools", "check", "writes.cpp")
    out = os.path.join(WORK, "writes-" + hashlib.sha1(open(src, "rb").read() + repr(sorted(HARMLESS)).encode()).hexdigest()[:10])
    if not os.path.exists(out + ".txt"):
        mine = f"{out}.{os.getpid()}"  # several checks may start at once
        subprocess.run(["g++", "-O2", "-std=c++20", src, "-o", mine], check=True)
        open(mine + ".in", "w").writelines(f"{a:X} {z}\n" for a, z in size.items())
        with open(mine + ".sys", "w") as f:
            for n, a in IMPORTS.items():
                if n in HARMLESS or n.startswith("GX2Set") and n not in ("GX2SetupContextStateEx", "GX2SetSurfaceSwizzle"):
                    f.write(f"{a:X}\n")
                elif n in ("memcpy", "memmove", "memset"):
                    f.write(f"{a:X} 0 0 {1 << 32}\n")
        r = subprocess.run([mine, os.path.join(WORK, "text.bin"), f"{rpx.by_name['.text'].addr:X}", mine + ".in", mine + ".sys"],
                           capture_output=True, text=True, check=True)
        open(mine + ".txt", "w").write(r.stdout)
        os.replace(mine + ".txt", out + ".txt")
    WRITES[:] = open(out + ".txt").read().splitlines()
    builtins = {n: v for n, v in IMPORTS.items() if n in RUNTIME}
    SIZE.update(size)
    BUILTINS.update(builtins)
    if not os.path.exists(os.path.join(WORK, "mask.bin")):
        startup(rpx, size, builtins)
    return size, builtins


@functools.cache
def objects_of():
    """class -> where the original has its table's address in memory that can be written, once the program has started"""
    word = lambda a, part=None: int.from_bytes(DATA.get(a, 4, part) or b"", "big")
    out, names = collections.defaultdict(list), {}
    for base, _, part in (DATA.get(0x10000000, 4) and DATA.parts)[1:]:
        for i, (t,) in enumerate(struct.iter_unpack(">I", DATA.get(base, len(next(d for a, d, p in DATA.parts if p == part)) & ~3, part))):
            if not 0x10000000 <= t < 0x100D3B00 or t & 3:
                continue
            if t not in names:
                info = word(t + 4)
                text = DATA.get(word(info + 4), 200) if word(info) == 0x100D1258 else None  # the class of all type information
                names[t] = text.split(b"\0")[0].decode("latin1") if text else None
            if names[t]:
                out[names[t]].append(base + 4 * i)
    return dict(out)


class DATA:
    """the original's constants and initialised data"""
    parts = None

    @classmethod
    def get(cls, at, n, part=None):
        cls.parts = cls.parts or [(a, open(os.path.join(WORK, p + ".bin"), "rb").read(), p) for a, p in
                                  ((0x10000000, "rodata"), (0x100D3B00, "data"), (0x100D3B00 + 375456, "bss"))]
        return next((d[at - a:at - a + n] for a, d, p in cls.parts
                     if a <= at and at - a + n <= len(d) and (p == part or not part and p != "bss")), None)


class TEXT(DATA):
    @staticmethod
    def get(at, n):
        TEXT.all = getattr(TEXT, "all", None) or open(os.path.join(WORK, "text.bin"), "rb").read()
        return TEXT.all[at - 0x02000020:at - 0x02000020 + n]


SHARED = None


def one(path):
    known, size, builtins, only, runs, verbose = SHARED
    u = Unit(path, known)
    res, todo = u.check(size, builtins, {n for n in u.sigs if only in n} if only else None, runs, verbose)
    left = {n for n, r in res.items() if r[0] == "DIFF"}
    if left:  # clang tests one bit of a bool, the original the whole byte: both are right, so either may agree
        second = Unit(path, known, ("-fno-strict-bool",))
        second.bind.update(u.bind)
        again, _ = second.check(size, builtins, left, runs, False)
        res.update((n, r) for n, r in again.items() if n in left and r[0] == "SAME")
        left = {n for n in left if res[n][0] == "DIFF"}
    if left:  # one side may have a small function built in that the other calls: run it for real on both
        third = Unit(path, known)
        third.bind.update(u.bind)
        third.wide = True
        rest = {n for n in third.sigs if (only or "") in n and res.get(n, "?")[0] != "SAME"}
        again, _ = third.check(size, builtins, rest, runs, False)
        good = {n: r for n, r in again.items() if r[0] == "SAME"}
        good = {n: r for n, r in good.items() if n in res or third.address(n)}
        u.bind.update((n, third.address(n)) for n in good if not u.address(n))
        res.update(good)
    return [(u.address(n), n, *r) for n, r in res.items()], len(u.own) - len(todo), u.bind, u.proved(res), \
        [(n, a) for n, a in u.bind.items() if a >= 0x10000000 and n in u.shared]


def safe(path):
    try:
        return path, one(path)
    except (SystemExit, Exception) as e:
        return path, str(e)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--runs", type=int, default=200)
    ap.add_argument("--only")
    ap.add_argument("--all", metavar="PART", help="every source file whose path fits this pattern; results go to build/results.csv")
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    global SHARED
    size, builtins = prepare()
    known = names()
    SHARED = known, size, builtins, a.only, a.runs, a.v
    files = a.files
    if a.all is not None:
        old = os.path.join(ROOT, "build", "results.csv")
        had = {r["file"] for r in csv.DictReader(open(old))} if os.path.exists(old) else set()
        had = {f for f in had if any(os.path.exists(os.path.join(d, f)) for d in (ROOT, os.path.join(ROOT, "..", "tp")))}
        own = {os.path.relpath(os.path.join(d, n), ROOT) for top in ("src", "libs") for d, _, names in os.walk(os.path.join(ROOT, top)) for n in names if n.endswith((".cpp", ".c"))}
        files = sorted(f for f in {f for f, _ in [*known[2], *HINTS]} | had | own | set(refbuild.sources(())) if re.search(a.all, f))
    rows, count, bad, proved, placed = [], collections.Counter(), [], [], collections.defaultdict(collections.Counter)
    with multiprocessing.get_context("fork").Pool(min(len(files), int(os.environ.get("JOBS", 10)))) as pool:
        for path, r in pool.imap(safe, files):
            if isinstance(r, str):
                bad.append(f"{path}: {r if a.all is None else r[:200]}")
                continue
            res, without, bind, proof, data = r
            lost = [x[1] for x in res if not x[0]]
            if lost:  # a result without a place is no result
                bad.append(f"{path}: no address any more: {' '.join(lost)}"[:300])
                res = [x for x in res if x[0]]
            for n, x in data:
                placed[n][x] += 1
            proved += [(path, *x) for x in proof]
            count.update(x[2] for x in res)
            rows += [(f"{at:08X}", path, n, state, text) for at, n, state, text, _ in res]
            if a.all is None:
                print(f"== {path}: {dict(collections.Counter(x[2] for x in res))}, {without} without an address")
                for at, n, state, text, more in sorted(res):
                    print(f"{state:5} {at:08X} {n[:70]} {text}")
                    if a.v:
                        print("\n".join(more))
                if a.v and bind:
                    print("learned:", {n: f"{x:08X}" for n, x in bind.items()})
    if a.all is not None:
        old = os.path.join(ROOT, "build", "results.csv")
        if os.path.exists(old):  # files outside the pattern stay; a file that is no longer checked goes
            rows += [tuple(r.values()) for r in csv.DictReader(open(old)) if not re.search(a.all, r["file"])]
        with open(os.path.join(ROOT, "build", "results.csv"), "w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(("address", "file", "name", "state", "text"))
            w.writerows(sorted(rows))
        learned = os.path.join(ROOT, "build", "learned.json")
        found = json.load(open(learned)) if os.path.exists(learned) else {}
        for n, v in placed.items():
            x, k = v.most_common(1)[0]
            if k >= 2 and k >= 0.7 * sum(v.values()):
                found[n] = f"{x:08X}"
        save(learned, found, indent=0, sort_keys=True)
        votes = collections.defaultdict(collections.Counter)
        for _, n, at, _ in set(proved):
            votes[n][at] += 1
        taken = collections.defaultdict(collections.Counter)
        for n, v in votes.items():
            at, k = v.most_common(1)[0]
            if k >= 0.7 * sum(v.values()):
                taken[at][n] = k
        fixed = {n: f"{at:08X}" for at, v in taken.items() for n, k in v.items() if k >= 0.4 * v.most_common(1)[0][1]}
        old = os.path.join(ROOT, "build", "proved.json")
        if os.path.exists(old):
            fixed = {n: x for n, x in json.load(open(old)).items() if n not in votes} | fixed
        save(os.path.join(ROOT, "build", "proved.json"), fixed, indent=0, sort_keys=True)
        print(f"{len(files)} files, {dict(count)}, {len(bad)} files failed, {len(fixed)} names proved")
    print("\n".join(bad[:12]))


if __name__ == "__main__":
    main()
