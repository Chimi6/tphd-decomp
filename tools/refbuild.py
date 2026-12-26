"""Compiles the reference decomp for PowerPC with clang, only to compare its functions with the HD game's.

  tools/refbuild.py [--version N] [--jobs 6] [path part ...]      objects go to build/ref/<version>/
"""
import argparse
import collections
import concurrent.futures
import os
import re
import subprocess

from rpx import ROOT

CLANG = [os.path.join(ROOT, "build", "ghsclang", "clang"), "-resource-dir", os.path.join(ROOT, "build", "ghsclang", "resource")]
TP = os.path.abspath(os.environ.get("TP_DECOMP", os.path.join(ROOT, "..", "tp")))
NAMES = {0: "GZ2E01", 4: "RZDE01_02", 10: "Shield"}
VERSION = int(os.environ.get("REF_VERSION", "4"))  # the reference's own version that is closest to HD
FLAGS = ("--target=powerpc-unknown-eabi -mcpu=750 -O2 -finline-hint-functions -fno-exceptions -fno-rtti -ffreestanding "
         "-fno-unwind-tables -fno-asynchronous-unwind-tables -fno-strict-aliasing -fwrapv -ffp-contract=on -funsigned-char "
         "-fno-threadsafe-statics -fkeep-persistent-storage-variables -fno-sized-deallocation -fcheck-new -fno-delete-null-pointer-checks -fno-strict-return -fno-lifetime-dse -fno-vectorize -fno-slp-vectorize -fno-builtin -ffunction-sections -w -ferror-limit=5 "
         "-fms-extensions -Wno-narrowing -Wno-register -Wno-everything -D__GEKKO__").split()


def includes(version):
    sdk = "revolution" if version >= 3 else "dolphin"
    msl = "libs/PowerPC_EABI_Support/MSL/"
    return ["include", f"build/{NAMES[version]}/include", f"assets/{NAMES[version]}", "src", msl + "MSL_C/MSL_Common/Include",
            msl + "MSL_C/MSL_Common_Embedded/Math/Include", msl + "MSL_C/PPC_EABI/Include",
            msl + "MSL_C++/MSL_Common/Include", "libs/PowerPC_EABI_Support/Runtime/Inc", "libs/JSystem/include",
            f"libs/{sdk}/include", f"libs/{sdk}/include/{sdk}"]


def case_links(version):
    """The reference is written for a file system that ignores case: links for the names that differ."""
    links = os.path.join(ROOT, "build", "ref", f"case{version}")
    have, exact = {}, set()
    for inc in includes(version):
        for d, _, names in os.walk(os.path.join(TP, inc)):
            for n in names:
                rel = os.path.relpath(os.path.join(d, n), os.path.join(TP, inc))
                exact.add(rel)
                have.setdefault(rel.lower(), os.path.join(d, n))
    wanted = set()
    for top in ("src", "include", "libs"):
        for d, _, names in os.walk(os.path.join(TP, top)):
            for n in names:
                if n.endswith((".h", ".cpp", ".c", ".pch", ".inc")):
                    text = open(os.path.join(d, n), errors="replace").read()
                    wanted.update(re.findall(r'^\s*#include\s*["<]([^">]+)[">]', text, re.M))
    for w in wanted - exact:
        if w.lower() in have:
            at = os.path.join(links, w)
            os.makedirs(os.path.dirname(at), exist_ok=True)
            if not os.path.lexists(at):
                os.symlink(have[w.lower()], at)
    return links


def sources(parts):
    for top in ("src", "libs/JSystem/src"):
        for d, _, names in sorted(os.walk(os.path.join(TP, top))):
            for n in sorted(names):
                p = os.path.relpath(os.path.join(d, n), TP)
                if n.endswith((".cpp", ".c")) and (not parts or any(q in p for q in parts)):
                    yield p


def arguments(path, version, first=()):
    """clang's arguments for a file; first: folders searched before the reference's"""
    std = ["-x", "c++", "-std=gnu++20", "-include", os.path.join(ROOT, "tools", "ref_prelude.h")] if path.endswith(".cpp") \
        else ["-std=gnu99"]
    wii = ["-D__REVOLUTION_SDK__", "-DWIDESCREEN_SUPPORT=1"] if version >= 3 else []
    folders = [*first, *(os.path.join(TP, i) for i in includes(version)), os.path.join(ROOT, "build", "ref", f"case{version}")]
    return [*std, *FLAGS, f"-DVERSION={version}", *wii, *(x for i in folders for x in ("-I", i))]


def compile_one(path, version, extra=()):
    out = os.path.join(ROOT, "build", "ref", str(version), path + ".o")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    # with our own headers in front, or without them where that does not compile
    ours = [os.path.join(ROOT, i) for i in ("include", "src", "include/revolution", "libs/JSystem/include")]
    for first, define in ((ours, ["-DTPHD=1"]), ((), [])) if version == VERSION else (((), []),):
        src = os.path.join(ROOT, path)  # our own version of the file, if we have one
        cmd = [*CLANG, *arguments(path, version, first), *define, *extra, "-c", src if first and os.path.exists(src) else path, "-o", out]
        r = subprocess.run(cmd, cwd=TP, capture_output=True, text=True, errors="replace")
        if not r.returncode:
            if version == VERSION and not define:
                print(f"{path}: only without our headers", flush=True)
            break
    return path, r.returncode, [m for m in re.findall(r"(?:fatal )?error: .*", r.stderr)], r.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--version", type=int, default=VERSION)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("-v", action="store_true")
    ap.add_argument("parts", nargs="*")
    a = ap.parse_args()
    case_links(a.version)
    good, why, bad = 0, collections.Counter(), []
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for p, code, errors, full in ex.map(lambda p: compile_one(p, a.version), list(sources(a.parts))):
            good += code == 0
            if code:
                bad.append(p)
                why[errors[0] if errors else "?"] += 1
                if a.v:
                    print(p, "\n".join(full.splitlines()[:12]))
    print(f"version {a.version}: {good} compiled, {len(bad)} not")
    for e, n in why.most_common(14):
        print(f"{n:5} {e[:150]}")
    open(os.path.join(ROOT, "build", f"ref_failed_{a.version}.txt"), "w").write("\n".join(bad))


if __name__ == "__main__":
    main()
