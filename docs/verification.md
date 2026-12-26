# Verification

`tools/check.py <source file>` runs the original machine code and our source side by side.

1. Our source is compiled for the same processor by `tools/ghsclang`: clang, changed to lay out classes like the original's
   compiler (vtable pointer after the members, 8-byte table slots, one slot for a destructor).
2. Both run in a small PowerPC interpreter, `tools/check/engine.cpp`, with the same registers and memory. Memory nobody has
   set gets a value made from its address, so any pointer can be followed.
3. Calls to other functions are recorded, not run. Both sides get the same made-up result; in a third of the runs the call
   also changes memory. If only one side has a small callee built in, it is run for real on both.
4. When a branch has gone only one way, the next inputs are made to send it the other way.
5. Compared: the return value, memory written between calls and at the end, and each call's target, order and arguments,
   including those on the stack and structs the callee only reads. Floats may differ in the last digits.

| State in `config/progress.csv` | Means |
|---|---|
| `named` | we are sure which function it is, but it differs from the source we have |
| `written` | no difference found, but some instructions never ran |
| `verified` | no difference found, and every instruction ran on both sides |

## How far to trust it

It is a test, not a proof. `tools/check_selftest.py` breaks single instructions in functions that passed: 97.3 % of 942
mistakes were noticed (60 actor files). Half of the rest left out a call to a destructor that does nothing.

Not compared: the contents of a buffer on the stack that the callee may write to (it could be uninitialised), and the
number of arguments of indirect calls. Not supported: paired-single loads with quantised formats.
