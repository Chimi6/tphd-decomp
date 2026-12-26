#!/usr/bin/env python3
"""Write include/assets/*.h: names and sizes of the data the GameCube sources include from their disc.

We have no such data and need none: the HD game's own is in its executable. The declarations are enough to compile."""
import os
import re

import refbuild

ROOT = refbuild.ROOT


def main():
    conf = os.path.join(refbuild.TP, "config", "GZ2E01")
    size = {}
    for d, _, names in os.walk(conf):
        if "symbols.txt" in names:
            for m in re.finditer(r"^(\S+) = \S+ // type:object size:0x([0-9A-F]+)", open(os.path.join(d, "symbols.txt")).read(), re.M):
                size.setdefault(m[1], int(m[2], 16))
    out = os.path.join(ROOT, "include", "assets")
    os.makedirs(out, exist_ok=True)
    n = 0
    for part in re.split(r"^ *- symbol: ", open(os.path.join(conf, "config.yml")).read(), flags=re.M)[1:]:
        name, header = part.split()[0], re.search(r"header: assets/(\S+)\.h", part)
        if not header or name not in size:
            continue
        text = f"extern u8 {name}[0x{size[name]:X}];"
        if "custom_type: matDL" in part:  # a display list with the address of a texture in it
            text = f"#define {header[1]}(texture) {text}"
        open(os.path.join(out, header[1] + ".h"), "w").write(f"// made by tools/asset_stubs.py\n{text}\n")
        n += 1
    print(n, "headers")


if __name__ == "__main__":
    main()
