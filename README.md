# Twilight Princess HD decomp

A work-in-progress decompilation of *The Legend of Zelda: Twilight Princess HD* (Wii U, USA, Rev 2) into readable C++.
Most work so far is on tools: which function is which, and a checker that compares our source with the original's behaviour.

**No game files are in this repository.** You need `code/Zelda.rpx` from your own copy of the game
(SHA-256 `28922198517578c9261ac0b0b04a586252033d3bbcf7980b79e37638775b12a9`).

## What counts as done

The game was built with Green Hills' compiler, which is not freely available, so a byte-identical rebuild is not the
measure. A function counts as **verified** when the rewritten source does the same as the original machine code in tests:
same results, same memory writes, same calls. How: [docs/verification.md](docs/verification.md).

## Reference

[zeldaret/tp](https://github.com/zeldaret/tp), the decompilation of the GameCube and Wii game (CC0), is the guide for names
and structure. HD grew from the Wii version, and many functions did not change. `src/`, `include/` and `libs/` here hold only the files that
differ for HD; all others are used from the reference as they are. Either way a function counts only once it passes the check
against the HD game's own code.

## Set-up

```sh
python3 -m venv .venv && .venv/bin/pip install capstone numpy
cp /path/to/your/code/Zelda.rpx orig/
git clone https://github.com/zeldaret/tp.git ../tp     # or set TP_DECOMP
.venv/bin/python tools/functions.py                    # finds all functions
.venv/bin/python tools/files.py                        # which source file each came from
tools/ghsclang/build.sh                                # clang with the original's class layout (needs LLVM's libraries)
.venv/bin/python tools/refbuild.py                     # compiles the reference for comparison
.venv/bin/python tools/match.py                        # which function is which
.venv/bin/python tools/check.py --all .                # original and source side by side
.venv/bin/python tools/record.py                       # config/progress.csv
.venv/bin/python tools/progress_rows.py                # data for the progress page
python3 -m http.server -d page 8000                    # the progress page: http://localhost:8000
```

| Folder | Holds |
|---|---|
| `include/` (later `src/`, `libs/`) | the files that differ from the reference |
| `config/progress.csv` | name and state of each function worked on |
| `tools/` | our tools for `Zelda.rpx` |
| `page/` | the progress map |
| `docs/` | what we know about the executable, and how functions are verified |

Not affiliated with or endorsed by Nintendo.
