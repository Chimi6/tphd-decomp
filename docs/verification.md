# Verification

`tools/check.py <source file>` runs the original machine code and our source side by side.

1. Our source is compiled for the same processor by `tools/ghsclang`: clang, changed to lay out classes like the original's
   compiler (vtable pointer after the members, 8-byte table slots, one slot for a destructor).
2. Both run in a small PowerPC interpreter, `tools/check/engine.cpp`, with the same registers and memory. Memory nobody has
   set gets a value made from its address, so any pointer can be followed.
3. Calls to other functions are recorded, not run. Both sides get the same made-up result; in a third of the runs the call
   also changes memory (a difference in such a run only is noted, and the function does not count as verified). If only one side has a small callee built in, it is run for real on both.
4. When a branch has gone only one way, the next inputs are made to send it the other way. For that, the interpreter knows
   for each value which input it came from and what was done to it (sums, masks, float arithmetic, conversions, texts,
   jump tables), and works backwards. A null pointer that stops a run becomes an object, an endless counter a small one.
   It goes on until every branch is reached, nothing new comes, or about two seconds have passed.
   Conditions joined in the condition register are taken apart. Four kinds of runs are added when they are needed:
   a run that got somewhere new but compared "not a number" is done again with everyday numbers where the function reads floats;
   when a place in memory was looked at before and is needed with another value now, a call in between changes it, if that callee
   can write there; at the end, every call returns 1 (or 0) and memory is full of 0 (or 1), for code that counts how many of 50
   things are so. If that helps, as many calls as the constants the function compares with, and a few more or fewer, return 1.
   A number that is compared with a constant is also made equal to it, one less and one more, so that a limit that is off by one shows.
   What is still missing then is hunted. The checker follows a run that came near a missing piece of code, branch by branch:
   - The branch that was left the wrong way nearest to the goal is turned, by a change of the input that keeps the branches needed
     before it as they were: all comparisons with the same field are looked at together. If they contradict each other, a call in between changes the field.
     The next run shows what has to be turned next, up to 40 times, and every other hunt turns the branch where the goal was lost for good instead.
   - Where no way back from a comparison is known (a sine, a product of two inputs, a table), one input that the value depends on is
     still known. Numbers are tried for it, and the search goes on where the two sides come closer. Counters and flags have none:
     then one of the branches before is turned, also one in a function that was called.
   - What the function has written itself can only be changed by a later call, one that can write there.
   - "Not a number" is replaced where it was compared, a null pointer gets an object, an endless loop an end.
   - When a hunt reaches something new, the same is done with eight other memories, so that the new code is not seen with one input only.
   - Inputs that came nearer than all before are kept for the next hunts. After 30 hunts for one branch without anything new, or half as much
     time again as the search before, it ends.
   - A field that has to be the address of a text or table gets each side's own address of it, once both sides have compared the same
     field with equal texts or tables. Any other address of the program that our code does not name is not tried.
   - Where the branch before the goal depends on no input but on how often a loop went round, the hunt turns the branch at which the loop
     was left, and goes on as long as the loop goes round more often. In the same way, a loop that passed the goal and was left later is made to go on.
   - What a call before has put into a place counts as its value there, not what the memory held at the start.
   - Inputs that wait for their turn take at most about 100 MB for a function: beyond that a branch has only one waiting until others are used up. That
     changes which inputs are tried, not how a run is compared.
   - A run is cut off after 60,000 instructions. If it got somewhere new by then, or if all memory was full of the same, it is made once more with
     2,000,000, when nothing else is left to try, at most eight times for a function and less if that takes long or does not help, so that loops over a thousand and more elements come to their end. It is compared like any other run: one that is
     still cut off counts for nothing.
   A text that is made equal to a constant one is filled up to the end of its last word with what fills the constant: the original compares whole words.
   Numbers that lie among the addresses of the code but are not the start of a function (the ids of sounds) are tried like other numbers.
   These runs are compared like all others; code that the data flow below proves unreachable is not hunted.
5. The game's constants are as they are after start-up: the original's 1,063 start-up functions are run first, and so are ours.
6. A callee counts as built in only if the other side has no call of it anywhere (or it just looks something up), and the
   input that led there is tried again with eight other memories.
7. Compared: the return value, memory written between calls and at the end, and each call's target, order and arguments,
   including those on the stack (the original's compiler passes floats after the eighth as doubles there, ours does not) and
   structs the callee only reads. Floats may differ in the last digits; a byte or a half word that was written has to be the same,
   whatever number it makes with the bytes around it. Debug messages
   are no part of it: HD left some out and translated others. Nor is the registration of destructors for the end of the
   program, which never comes.
   A local variable whose address is passed is compared too, where the callee reads it before writing there: a data flow over
   the callee's code (`Peek` in the engine) says which bytes that are, through its own calls three deep. Compared are bytes
   both sides have written since the function began and no other callee can have changed since, and words that the original has set and ours never did.
   What only the original left unset does not count, and where the callee's code cannot be followed nothing is said to be read.
   The same goes for the function that is checked: if it has more than eight float arguments, each side finds the rest on the stack in its own form, with the same values.
8. A run is left out, not counted as equal, if the original itself loses its return address in it and ours does not: the made-up
   input led it past the end of a table on its stack, which no real input does. The other way round it is a difference.

9. A variable that the original leaves unset on some way is kept by its compiler in one of the registers r14 to r31 or f14 to f31, which the
   function has saved at its start: what it reads there is what its caller left. So when a run differs and the original has saved such registers, the original runs again
   four times with other numbers in them (0, all bits, two others). What changes in the arguments of its calls, its writes and its result depends on a variable
   without a value and is not compared, all the rest is. If bits of the register went into a word as they are, only these bits are left out. If the way through the code
   changes, what comes before the first call that differs is compared, and then the run is left out: `[the way depends on a register the original never set x3]`.
   This is only ever asked about the original. A variable that ours leaves unset where the original sets it is a difference like any other.
   Where ours passes something else than the original's leftover, the line says so: `[the original never set f1 at 0287C7DC x130]` is the argument in f1 of the call at that address.
   Our source has probably set a variable there that the original's source did not.
10. A made-up number of elements can be larger than the array, and the loop then writes over the number itself, which the original has read once and ours reads again.
   When a run differs, the original runs once more and is watched: which numbers in memory its loops count to (they get into the count register, or are compared
   with a register), and whether a store that went on from place to place in such a loop writes over one of them. What comes before the call in front of that store is compared, then
   the run is left out: `[a loop of the original wrote over the number it counts to x21]`. With a real number of elements this cannot happen, and smaller numbers are compared as always.
11. The original's compiler leaves out a null test after the pointer was used, ours keeps it. When a run differs, and the original had read or written outside
   0x00100000 to 0xFFF00000 before, where the console has no memory, the game would have stopped there: what comes before is compared, then the run is left out and the search goes on with
   objects in place of the null pointers. That only ours reads there is no excuse. From the first such run on, only runs in which the original
   stays inside the memory show that an instruction was compared; what had run only in others counts as not run. If no such run was equal, the proof is `weak`.
12. A made-up index can lead past the end of a table. There lies another variable, and our compiler puts others there. So when a run differs, both sides run
   once more and are watched: for each register it is known from which address of the program or of the stack it was made. If the original reads, writes or passes a
   place outside of a table, only what comes before is compared, and the search goes on: `[both went past the end of a table x21]`. For that, all of this has to be so:
   - Ours goes past the end of the same table to the same place, counted from its start. A test of the index that only one side makes, another index or another
     size of the elements is a difference as before.
   - It is the same table: at the same address, or with the same contents over the whole length of ours.
   - The place is outside of the original's table too. How long ours is, our object file says, or for a local variable the compiler (`-Rpass-analysis=stack-frame-layout`).
     Of the original's it is known where its program names the next address behind the length of ours: something else starts there, and only places behind that count.
     A local table lies in the frame, so what is outside of the original's whole frame is outside of the table. If a place in the frame lies in front of the next address,
     the first 16 bytes that the original has written behind the length of ours must be words that ours has written too, and as often: the next element of a longer table would not be.
   So a table of ours that is too short is still noticed: the original then reads the element we lack, in front of the next address, and that is a difference.
   Code that ran only in such runs counts as not run, also if the runs came out equal, once one had to be left out. After each, the same input is tried with the first, the last
   and another index inside the table, so that what follows is compared with real elements.

| State in `config/progress.csv` | Means |
|---|---|
| `named` | we are sure which function it is, but it differs from the source we have |
| `written` | no difference found, but some instructions never ran |
| `copy` | the same code as a verified inline function, once more for another source file (see "Copies") |
| `verified` | no difference found, and every instruction ran on both sides, in runs that were compared to the end (a jump that never ran does not count: it does nothing by itself) |

Also not counted is code that can never run, which one of the two compilers left in: asking for memory in the constructor of
a member (its address is never null), null tests of a pointer that was used on every way before, the `delete` at the end of a
destructor that is not the deleting one, `x > 32767` for a 16-bit number, and "the words differ but the letters do not" for a
text that fills its last word.

Most of these are found by a data flow over the function's code (`Flow` in the engine), which is only made when something did not run.
It proves that no input reaches an instruction; that it did not run is never a reason. Where the flow cannot follow (a jump
through a pointer that is not a row of jumps, too many changes) nothing is left out.

- For each register it knows the range of the value, signed and unsigned, which bits can be set, and a name: two registers with
  one name hold the same value, also the same sum, mask or member read twice with no write or call in between. A branch narrows
  the range for the name, and for what the value was made from (a sum, a mask, `|x|`). Where ways meet, ranges are joined and
  different values get a new name; a value that is made anew loses what was known. A call spoils the registers a call may spoil.
  So these never run: tests that an earlier one decided, the default of a complete switch, a loop unrolled eight times for at
  most four rounds, and null tests of an address.
- An address the function reads or writes through is between 0x00100000 and 0xFFF00000, where all memory of the console is; so are
  `this` and the place for a returned object. Small types, what our source reads as a `bool`, and results of functions that return
  small types have their ranges. The hidden argument of a destructor is known, and so are constants in memory that cannot be written.
- Floats have ranges too: clamping a number twice leaves a second test that never holds. "Not a number" does not count, as in the runs.
- The range of a float also goes through sums, products, absolute values and the choice of the smaller or larger of two, each time a little
  wider than any rounding. So a time that was limited to 100 is never above 2147483648, and `|x| < -0.9` never holds.
- A range that grows with every round of a loop stops at the numbers the code compares with, before it is given up. The count register has a range too.
- What was written to a place is known when it is read again, as long as only places at other distances from the same address were written
  in between. A write through another address or a call ends it.
- Two places at known distances from the same address are compared by these distances: no object goes round the end of the memory.
- If something is still open, a second flow keeps ways apart on which a counter, or a register that is set to a number in one place and compared
  with one in another, holds different known numbers (or distances from one address). So it goes through a loop with a constant number of rounds
  round by round and finds what a `switch` in it never gets to, or the end of a clearing loop that is unrolled. A counter with more than 62 values at one place, or more
  than 500 combinations there, are taken together again; if that leaves something open, it is tried with 140 and 2,000, which only small functions
  can afford. Each try has a limit of work and of memory (about 100 MB), and proves nothing when it gets there.
  It is only made late, when the hunts have found nothing for a while, and not in the short runs that learn addresses. An instruction is unreachable if one of the two flows proves it.
- A part of a function (see below) starts with what its caller passes: the ranges of the arguments r3 to r10 and f1 to f8, joined over all the calls of it. So
  `this` is known not to be null in a constructor that was kept apart, and so are constant arguments. This holds only for a part that no other function calls, that does
  not call itself and whose address appears nowhere else in the program, and only if the flow over the caller came to an end: the ranges of the caller hold for every
  input, so there is no other way into the part. If one of the three is not certain, nothing is known about the arguments, as before.
- What can only end in a read or write through null is no way of the game either, such as `p ? &p->x : nullptr` with the result used at once.
- Two texts are compared word by word, and letter by letter where the words differ. If the constant ones end with the last byte of a
  word at that place, "the words differ but no letter does" cannot be.

`FLOW=1` in the environment makes the flow for every function, and `FLOWLOG=<file>` collects what the engine says about it
(`check.py` shows none of it otherwise):

- `FLOW`: an instruction ran although it was called unreachable. That is a mistake in the flow.
- `WILD`: the same, but only in runs that had read or written at an address where the console has no memory before that (for a way that
  can only end in such an access: that went through it). The interpreter lets a run read there and go on, the game would stop.
  So the claim holds for the game.
- `FLOWN` and `LOST`: address, size, instructions that ran and instructions called unreachable, for each flow made or given up.
- `DEAD`: an instruction of ours that was not counted, for whatever reason.

In 7,879 functions of 140 files there was no `FLOW`. `WILD` appeared in two of them, where a null test follows a use of the pointer or
the null pointer itself is read through. 37 functions were given up. 3,141 of 607,490 instructions were called unreachable.

What is one function in our source can be several in the original: its compiler kept constructors and long helpers apart.
A function without a name that is called from one place only is run as a part of its caller. It is listed as `NAME.part`,
and it is `verified` when the caller was found equal and every instruction of the part ran.

## Start-up functions

Each source file has one function that runs before `main` and builds the file's global objects. The executable has a table of all 1,063.
Clang makes one for the file's own variables and one more for each static member of a template: the checker joins them, in this order.
The original's compiler also builds `JASPoolAllocObject<Z2SoundHandlePool>::memPool_` in nearly every file, behind a guard word that is
shared by all (0x1012F600: 1 once the pool is built). `tools/template_statics.h` makes ours do that in every file that has the header.
The word at 0x100D3B00 is the first record (next, object, destructor) of the list of what to destroy at the end of the program;
only the first file's start-up function uses it, for the same pool. The list is not compared, the building of the objects is.

While one of these functions is checked, nothing is built yet: the original's data is as it is in the file, and memory without data holds
anything but zero. (All other functions find the objects built.) So an object that ours does not build shows, also one that would be all zeros.
A variable of ours that the compiler has filled itself, with no code for it, starts with that value on our side, for the original may
build it now. Where such a variable lies is found by the class table in it, if the original has one object of that class only, or
by its contents after the start, if they fit in one place only within 2 KB of what the start-up function names. A constant of ours is never looked for in the memory that is empty in the file: it has its value there from the beginning.

`tools/starts.py` finds the file: a start-up function is the last function of its file, so what lies between two of them belongs to one
file that has one. That names the function; it counts only if the checker finds that it builds the same objects at the same
addresses with the same arguments, in the same order. In a sample of 138 files 132 did. The others
do not have the sound header in our source, or have it where the original does not.
Of 708 mistakes planted in such functions, all but one were noticed (94 of them calls left out), apart from the 149 in what is only told to
the list for the end of the program.

## Copies

The original's compiler wrote inline functions and templates out in every source file that used them, ours merges them.
`tools/copies.py` compares the machine code of a function without a name with that of verified ones. It is a copy only if

- every instruction is the same word, or a branch or a half of an address;
- every call goes to the same function or to one that is itself a copy by this rule, every jump inside to the same place;
- every address is the same, or that of a constant that is read with one instruction and has the same bytes, of the same
  text, or of the class table of the same class, its entries being the same or copies. Data that can be written has to be the same variable;
- a destructor that is registered for a global object is registered for the same object;
- it has at least six instructions, only one name fits, that name is an inline function, and its place among the
  start-up functions tells the source file.

What is equal but fails the last point is not counted. Copies are a state of their own, not `verified`: the checker has run one of them only.
`tools/copies.py --test` changes one word in each of up to 300 copies (a call's target, an offset, a constant, an address), and the same
in functions that are equal but not counted. All 300 and 238 changes were noticed. `--groups N` lists the largest groups of equal functions without a verified one.

`tools/inline/` has files that make our compiler write out inline functions it would always build in, so that one of each can be checked.

## How far to trust it

It is a test, not a proof. `tools/check_selftest.py` breaks single instructions in functions that passed: 95.2 % of 9,462
mistakes were noticed (a sample of 60 files). The rest that was looked at mostly changed something that is not compared,
see below, or something that makes no difference, such as leaving out the call of an empty function.

Random numbers never make a valid collision mesh, so `tools/check/scenes.py` builds some for the functions that search one.
It found two names that were swapped although both functions had been equal in every run that ended early.

Not compared: bytes that the original copies without ever having set them (gaps in structs), a local variable passed to a function called through a pointer or whose code cannot be followed (it could be an output that is not set yet), and the
number of arguments of indirect calls. The buffer for a returned struct is compared only at the end. An argument that the called function never reads may differ too,
and so may one that the original passes without ever having set it. Paired loads work for floats and the four integer formats the game sets up; its other formats are not supported.

The original sometimes leaves a variable or its own result without a value. A result does not count when the function returns a number
and the register still holds the pointer of its first argument, or when nothing was ever put into it. An argument does not count when it
comes from one of the registers r14 to r31 that the function saved at its start and has not set since, unless ours passes an address there.

A run in which one side reads, with an index, a place on the stack that nobody has written is left out as well: the index is past the end of a local table.

In the runs in which calls change memory, the pointer from an object to its class table and the entries used through it stay as they are, once a virtual call has shown where they lie.

Of a struct that is passed, only the bytes count that the callee may read. Bytes are left out only if the data flow over the callee followed every use of the pointer.

The original has some class tables, and the inline functions in them, once for each source file. Two of its tables count as one if their type
information has the same identity (one word for the whole program) and the same name, and if they have the same length and equal entries:
the same function, or a copy with the same code apart from addresses.

A function whose name says that it is outside of a class and has no arguments gets none compared. The same goes for a few system functions such as `OSGetTime`.

`OSPanic` counts as a call, but its texts, file and line do not.

For a function that is only declared, its name tells which arguments point to a number or pointer it may set.

### Arguments that may be leftovers

A call can be made by code of the original that runs on both sides (a part that one side has built in), or go to a function nobody has declared.
Then it is not known which registers hold arguments. A difference in one that may be an argument marks the proof as `weak`, and the function
does not count as verified. `WEAK=1` in the environment, with `FLOWLOG=<file>`, writes down each such call and register.
What is certainly no argument leaves no doubt:

- When code of the original starts on our side, the registers that by its name and its instructions cannot be arguments get a marker value.
  A marker that reaches a call of that code is a leftover. Should the code use the register after all, the marker shows up as a difference.
- The same goes for r4 and f1 after that code has called a function whose declaration says that it does not return anything there.
- r4 gets no marker when the function of the original calls nothing and none of its instructions changes r4: the original's compiler knows that and keeps
  a value there over the call. Our side then keeps its own r4, and a difference in it shows as in any other register.
- Only runs that count as equal can leave a doubt: one that is left out, or repeated in another way, proves nothing either way.
- The second argument of a destructor says whether to free the memory: only that bit is compared.

The name of a constructor tells exactly how many arguments it has, so they are all compared, also when nobody declares it; a wrong one is a difference and
no doubt. The same holds for the compiler's helpers for 64-bit numbers, `operator delete` and some system functions, from a table (`FIXED` in `tools/check.py`).

The language does not say in which order the arguments of one call are worked out. So a value for a call may be read before or
after the other calls that only make arguments for the same call; everything else has to be in the original's order.

Left out, because the game never gets there: runs in which a pointer to a member of an object would be null, or in which
the function writes through null (constructors do that when they ask for memory, so such a run is repeated with calls that
never return null). Also runs in which our side reads past the end of one of our own tables. If all of a function's equal runs
were of such a kind, it does not count as verified. What our source reads as a `bool` holds 0 or 1.

Two different addresses count as equal when both point to the same text, or to constant tables with the same contents over
their whole length. An empty text without a name has to be one of ours: two places in the original's data are not the same. A function that is nothing but a jump counts as the one it jumps to.

## What the original's compiler does differently

Our clang is changed to do the same (`tools/ghsclang/ghs-layout.patch`), so that a correct source gives no false difference:

- The vtable pointer follows the members of the first class with virtual functions; padding at the end of a base is not reused.
- A class with virtual functions of its own shares only the vtable pointer of its first base: if that base has none, the class gets one.
- Plain `char` is unsigned.
- `&reference` is never null, so its conversion to a base class is not checked for it.
- `new X(...)` works out the arguments before it asks for memory, also checks a given place for null, and has the constructor
  ask for the memory itself. An array with a constructor or destructor starts with 8 bytes: its size in bytes and `~count`.
- A struct of 8 bytes or less without a copy constructor of its own is returned in registers. Any other class is returned
  through a hidden argument: before `this` if the class can be
  copied bit by bit, after it if not.
- A function's result is made in a variable of its own and copied to its place at the end, also a result without a name.
- A float becomes a small integer by way of `int`.
- A pointer to a virtual member function counts the destructor as one slot, as a direct call does.
- A destructor leaves out storing its class's own table when its body is empty, but always stores those of second bases.
- `delete p` for a class whose destructor is neither virtual nor inline is one call: the destructor gets a 3, checks for null
  and frees the memory itself, also if the class has an `operator delete` of its own.
- The class table pointers of an object are stored once, after the constructors of all its bases, also if one of these gets `this`.
- `array[i].f()` on an array of objects calls a virtual `f` directly; through a pointer, `p[i].f()`, it goes through the table.
- `*p` turned into a reference to a base class at another place in the object is checked for null, except `*this`.
- `return T(...)` with an inline constructor that calls something makes the object on the stack and copies it (2 cases).
- A local `static` number whose value is a sum, difference or quotient of floats gets it when the code first runs, behind a guard
  word (2 cases); the square of a constant does not (1 case).
- `a[i]` of an array variable with one element reads element 0, but `a[i]` that is an array itself and is only pointed to counts `i`. Other constant tables are read, not folded into the code. The square of a constant is worked out by the compiler.
- The difference of two pointers is divided as any other number: the compiler does not rely on it having no remainder. If the
  size is a power of two it is a plain shift, rounded down (8 bytes: 67 plain, none corrected for negative numbers).
- A `bool` is tested as a whole byte, not by its lowest bit.
- In a constructor or destructor a virtual call on `this` goes directly to the class's own function.
- A reference may be null after all: code that asks for it is kept.
- `p->~T()` with an inline destructor does nothing when `p` is null.
- In an inline function a local `static` array or class object with a constant value gets it when the code first runs, behind a guard word; in other functions it is plain data.
- Values may stay in registers over a call to a function of the same file that is known not to touch them.
- `new T()` of a class with virtual functions but no constructor of its own clears the memory before the constructors of its
  bases and members run, if these make a call (6 cases, no exception). It does not without the `()`, with a heap, an
  alignment or a place after `new`, or for a class without virtual functions.
- The two sides of an operator are not always worked out from left to right, see the next section.

### Which side of an operator comes first

Counted in the original: every place where our source has a call on one side and reads a member on the other, the calls match
one to one and the read is found on one side of the call only. A call of an inline function counts if it makes a real call.

| Source | Order in the original | For | Against |
|---|---|---|---|
| `x + f()`, `x - f()`, `x * f()`, also with a longer expression around the call | the call, then `x` | 272 | 8 |
| `x == f()`, `x < f()` | the call, then `x` | 94 | 6 |
| `p->getX() == f()`, `getX` being inline and only returning a member | `p`, the call, then the member | 12 | 8 |
| `p->getX() + f()`, the same with `this` | the call, then the member | 16 | 2 |
| `(x + 5) + f()` | as written | 50 | 19 |
| `f() + (x + 5)`, only for `+` and if `f` is not inline | the sum, then the call | 9 | 0 |
| `f() - (x + 5)`, `f() < (x + 5)` | as written | 60 | 0 |
| `f()->x = y` | the call, then `y` | 78 | 1 |
| `x += f()` | the call, then `x` | 56 | 7 |

`x` is a variable or member, also if it is turned into another integer type or pointer. For an integer that becomes a float
the count is 9 to 9: no rule was found, our compiler keeps the order of the source there, as it does for a pointer turned into
an integer (2 to 0). A member that the statement before has just written is not read again after the call: give the value a
variable of its own in the source. The object of a call may be read before or after
its arguments (`p->q->f(g())`: 312 after, 120 before); the checker accepts both.
In `(a - x) / (f() / y)` the original makes the call first (5 of 5, in two files).

Among the arguments of one call, those that make a call themselves are worked out first, those that only read a variable or
member after them: `f(x, g())` calls `g` and then reads `x`. Counted where the code is different with and without the rule, over
the whole game: 70 for, 7 against. An argument that is an address (`*matrix`) or a class object keeps its turn, and so do all of them if `f` is
built in: without these two conditions it was 10 to 9 in a sample of 173 files. `memcpy` is left out too (3 functions).

For a virtual call `p->f(g())` the pointer to the class table is read before `g` is called. `p` itself, if it is a member, is kept
over the call (131 to 29 where the function's place is read after `g`, without the material loaders). In the loaders, where an
inline function returns `p` (`a->getP()->f(g())`), it is mostly read again (102 to 42), so our compiler does that for inline
functions only. The function's place in the table is read before `g` too if `g` is a function without arguments (383 to 2) or if
`g` is the only call and a virtual function of the same object without arguments that returns no class, as in `p->f(p->g() | 1)`; otherwise mostly after it
(277 to 146 for direct calls with arguments or an object, most of the 146 in the material loaders; 122 to 124 for virtual
ones). If an expression makes several calls, the class table pointers for all of its virtual calls are read before
the first call, unless an inline function that itself calls something is part of the expression.

## Which function is which

`tools/match.py` uses strings, constants, calls, offsets and order. The order is well known: files are linked by name in
capitals (`src/d` and `src/d/actor` as one list), a file's start-up function is its last one, and inside a file functions are
in the order of a walk over the calls between them (`tools/order.py`). The system's functions are named by the executable itself.
