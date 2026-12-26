# The executable

`Zelda.rpx`, USA, Rev 2. PowerPC, big-endian, built with Green Hills' C++ compiler. Found with the tools here, 25 December 2026.

| | |
|---|---|
| Code | 12,912,640 bytes at 0x02000020, 46,936 functions, median 92 bytes, 8,564 of at most 8 bytes |
| Read-only data | 0x10000000, 867,056 bytes |
| Data, zeroed data | 0x100D3B00 and 0x1012F600 |
| System functions used | 359 in 15 libraries; 99 of them graphics (`gx2`), 154 `coreinit` |
| Names | none for the game's own functions. Relocations are complete for data addresses |

## How the compiler leaves things
- **Switches** are a computed jump into a row of branches right behind it: `bctr; b case0; b case1; ...`. There are 461. They are not separate functions.
- **Source files are linked in alphabetical order** in each folder: 386 of 394 steps between the actor files we recognise go up. So code between two known files belongs to the few files whose names lie between.
- Some source paths survive in texts (`E:\Projects\ZeldaTP\branch-amiibo\dolzel2\src\d_a_npc_ash.cpp`). HD-only files seen there: `TMGXSystem.cpp`, `DebugAutoTest.cpp`, `RVL_Wrap`.

## How sure is the map
- Every byte of code belongs to one function, and no call or pointer leads into the middle of one.
- **Open**: 41 jumps lead into the middle of another function; 2,591 functions have no reference to them that we see. Look at these cuts by hand.
- A source file is known for 21.8 % of the code (493 files): from texts only one file of the reference has, and from lying between two such functions.
