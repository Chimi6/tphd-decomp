# Verification (planned, not built yet)

Each function gets a test that runs the original machine code and our source side by side:

1. The original runs in a small PowerPC interpreter of our own, on the bytes of the player's `Zelda.rpx`.
2. Our source is compiled for the PC, with the original's 32-bit big-endian memory layout.
3. Both get the same registers and memory: edge cases, then random ones. Calls to other functions are recorded, not run.
4. Compared: return values, every byte written, and the order and arguments of calls.
5. The report says how many of the original's instructions ran. A function with parts that never ran is **written**, not **verified**.

| State in `config/progress.csv` | Means |
|---|---|
| `named` | we know which function of the reference it is |
| `written` | source exists |
| `verified` | the test passes and covers all its instructions |
