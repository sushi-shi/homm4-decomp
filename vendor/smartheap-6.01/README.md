# SmartHeap 6.01

The game links SmartHeap statically, the memory library of MicroQuill, later of Compuware: `malloc`, `free` and operator new of
the game come from it. The program names the version itself, in the text `SmartHeap601MutexMovShrName`.

The sources here are **reconstructed** from the machine code of the program, by the people of this project. One file stands for
each object of the maker's static library. Visual C++ 5.0 compiles them, LIB makes `haw32m.lib` of the objects, and LINK takes
the library as it took the maker's: `compiler = "msvc5.0"` and `flags = "smartheap_ox_gy_mt"` in `config/units.toml`.

The maker's source, headers and library are not here: SmartHeap's headers may not be passed on. What the files hold of the maker
is what the program holds: the names of the functions and of most variables, and the texts in its data: the maker's copyright
line (`defpool.c`), the names and messages of the errors (`error.c`), the title of the message box (`iowinapi.c`) and the names
of the mutexes (`syswin32.c`). Every comment and every declaration is ours.

- `smartheap.h` declares what the maker's DLLs export. Names, calling conventions and the number of parameters are those of the
  DLLs of versions 5.0 to 6.01.3 and of the debugging DLL `HA312W32.DLL`. The types and the names of the parameters are ours.
- `shi.h` has what the files share: the layout of a pool and its pages, the variables, the internal functions and the macros that
  take a lock.
- [include/smrtheap.h](../../include/smrtheap.h) is what the game itself is compiled with, also ours.

## What is exact

137 of the 141 functions that the program has of SmartHeap, and all of its data: `.data`, `.rdata` and `.bss` of the 18 objects
have the original's contents and order.

| # | File | Functions | Exact | Dropped, in the source | Dropped, only named | What it does |
|--:|---|--:|--:|--:|--:|---|
| 1 | `shmaljmp.c` | | | | | the mark that `malloc` is SmartHeap's, and the table of the C functions |
| 2 | `shnew.cpp` | 1 | 1 | 1 | | operator new and delete |
| 3 | `defpool.c` | 1 | 1 | | 1 | the pool that `malloc` and operator new use |
| 4 | `heap.c` | 31 | 29 | 7 | | blocks: taken from the pages of a pool, given back, changed in size |
| 5 | `info.c` | 10 | 10 | | 7 | the size of a pool and the walk through its blocks |
| 6 | `shmalloc.c` | 12 | 12 | | | `malloc` and its family |
| 7 | `shi_new.cpp` | 1 | 1 | | | what operator new calls; the maker's name of the file is not known |
| 8 | `syswin32.c` | 38 | 38 | 2 | 1 | memory, locks and shared pools, as Windows gives them |
| 9 | `pool.c` | 7 | 7 | 1 | 14 | pools: how they begin and end, and their settings |
| 10 to 12 | `defsizfs.c`, `defpagsz.c`, `defflags.c` | | | | | one default each of the default pool |
| 13 | `task.c` | 4 | 4 | | 4 | the pools of the program and the threads that report an error |
| 14 | `error.c` | 5 | 4 | | 1 | the error handler |
| 15 | `region.c` | 20 | 19 | | 5 | the memory that comes from Windows, cut into segments |
| 16 | `shnewhnd.cpp` | 1 | 1 | | | the handler of operator new |
| 17 | `check.c` | 9 | 9 | | | looks for damage in a pool and around a block |
| 18 | `iowinapi.c` | 1 | 1 | | | the message box of an error |
| | | 141 | 137 | 11 | 33 | |

"Exact" is: the section of the function has the program's bytes but for the fields that LINK fills in.
`homm4 build --fast heap` and so on compare them, and `homm4 link-diff` shows that the fields lead to the right places.

### What is not exact

For these four `homm4 link` puts the bytes of the original into the object, 2,316 in all, and says so each time. They are the only
bytes of SmartHeap that still come out of the original program.

| Function | File | Bytes | Where it differs |
|---|---|--:|---|
| `_shi_initPageHeaders` | `heap.c` | 496 | four instructions: which register the size of a block is read into first |
| `_shi_resizeVar` | `heap.c` | 464 | half of the instructions. The program compares 16-bit values through a slot of the frame where ours compares registers, has two slots where ours has one, and has the first `return 1` once where ours has it twice |
| `_shi_invokeErrorHandler1` | `error.c` | 720, and 12 of its exception table | ours also keeps `pool` and the number of locks in the frame and reads them back at the head of the `__finally` block; the program does neither |
| `_shi_sysAllocPool1` | `region.c` | 624 | the program has `ring` in a register and the rounded length in the frame, ours the other way round |

**A lead: another build of the compiler.** In three of the four the statements are right and one decision of the compiler is not, and
no form of the source moves it. One of them can be shown on six functions of a few lines: with our compiler (C2 11.00.7303, service
pack 3) every variable that lives in a register and is used behind a `__try` with `__finally` gets a place in the frame, is written
there in front of the `__try` and read back at the head of the handler, whatever the function looks like. `_shi_invokeErrorHandler1`
has two such variables in the program, and neither is written or read back. So either the maker's compiler was an earlier build of
Visual C++ 5.0, whose service pack is not proven anyway, or the function has a form that we did not think of. To be tried with
Visual C++ 5.0 without a service pack, which this project does not have.

Tried, so that nobody tries it twice:

- All four: 0 to 512 more declarations in front of the file, in steps of 8 and 16 (see [the number of
  declarations](#the-number-of-declarations)). None of the four moves.
- `_shi_initPageHeaders`. The program puts the size of the last block of headers into the register of `before`, forms `before &
  0xffff` in a scratch register of its own and adds the two into the register of `length`. Ours comes out in one of two ways only.
  If the size goes to `length` first (what stands there, or `length = _shi_sysSize(block); before = length;` as two statements),
  `length` is loaded in front of the comparison instead of behind it. If it goes to `before` first, the sum is formed in the
  register of `length` itself, one scratch register fewer is used, and all scratch registers behind it turn by one. Tried for the
  second way: the sum in 14 spellings (`+`, `+=`, the mask, a cast to `unsigned short`, `%`, `LOWORD`, either order), each in three
  forms of the block (nested `if`s, one condition, `goto`); a local of 16 bits or of 32 for the low word; an inline function for
  the sum; the sum as the argument without `length`; `before` and `length` as `unsigned long`, `unsigned int`, `int` and `long`;
  the limit of the first block as `min` and as `if`.
- `_shi_invokeErrorHandler1`. Ours has 188 bytes of locals, the program 184: the four more are the place where `pool` is kept. Without
  the local `task` there are 184, too, but only because `pool` then takes the place of `task`, so that is not taken. The loop behind the
  `__try` as `for`, as `while` with a body, with a counter of its own, without one loop or both: `pool` and the number of locks
  are written to the frame and read back in the handler each time. With `err.pool` in the loop `pool` is not, but then the loop
  reads the frame, which the program does not.
- `_shi_sysAllocPool1`. The compiler looks at values, not at variables: the rounded length in the parameter `size` in place of a
  local, `needed` set in a statement of its own, and 40 orders of the locals, at the top or in the block, all give the same code.
- `_shi_resizeVar`. Nothing new was tried: what the table says is read from the two listings.

## What is dropped

The original's LINK dropped 44 functions of the 18 objects, because nothing in the game reaches them. That they were there, and at
which place of which file, other versions of the library show: [config/retail/smartheap.tsv](../../config/retail/smartheap.tsv)
has their names, places, lengths and what they refer to.

Eleven of them stand in the source, as functions that the compiler compiles and LINK drops again. Nothing is put into an object
by a tool.

- **Operator delete** (`shnew.cpp`) is proven: LINK folded it into `free`, and the Polish 3.0 kept this copy.
- **Ten have a body of ours**, each under a comment that begins with `Dropped:`. The body says what the function does in the
  maker's DLLs of 6.00.3 and 6.01.3, written with the types and macros of this folder. The program has nothing to hold them against,
  so they are not exact and cannot be: `MemAllocFS`, `_shi_allocFS`, `MemFreeFS`, `shi_allocSmall`, `shi_freeSmall`,
  `MemPoolSetSmallBlockAllocator`, `MemPoolSetHighThreads` (`heap.c`), `MemPoolSetSmallBlockSize` (`pool.c`), `shi_sysReallocNear`
  and `_shi_getCurrentProcessID` (`syswin32.c`).
- **33 are only named**, in a comment `Dropped here:` at the place where the maker's file has them.

Why these ten and not all:

- `shi_sysReallocNear` and `_shi_getCurrentProcessID` name `HeapReAlloc` and `GetCurrentProcessId`. No function that stayed does, and
  the program still shows both: in the order of KERNEL32's imports and in the number of imports that the Rich header counts.
- The seven of `heap.c` stand between functions that stayed. Visual C++ 5.0 numbers every name that it meets, and the number that
  a later function finds decides some of its instructions ([below](#the-number-of-declarations)). With the seven in their places
  `shi_allocSmallSize` and `_shi_resizeExternal` are exact, without them they are not.
- `MemPoolSetSmallBlockSize` is there because `MemPoolSetSmallBlockAllocator` calls it.

## What proves it

- **The objects.** The Rich header of the program counts 18 objects that no compiler stamped. Which functions stand in one object,
  and in which order, other versions of the library show, and the other editions of the game, where the same pieces stand in
  another order ([linked-objects.md](../../docs/reference/linked-objects.md#smartheaps-objects)).
- **The compiler is Visual C++ 5.0.** Visual C++ 6.0 writes its number into every object, and the Rich header would count these 18
  under it. Each function is filled up to 16 bytes with `nop` inside of its section, where LINK fills with `int 3`. And the
  source here gives the program's bytes with it, for 137 functions of 141. The service pack is not proven: we compile with SP3,
  whose C2 is 11.00.7303.
- **The flags are `/Ox /Gy`.** All 18 files were compiled with each of these, and the functions that are not exact counted:

  | Flags | Not exact | |
  |---|--:|---|
  | `/Ox /Gy /MT` | 4 | the four above |
  | `/O2 /MT` | 4 | the code is the same: `/O2` is `/Ox /Gy /Gf`. But with `/Gf` the two texts of `error.c` stand the other way round in the object, and the program has them as without it |
  | `/Ox /Gy /ML`, or no library named | 4 | the code does not show which static C library was named. `/MT` is chosen: it is the game's |
  | `/Ox /Gy /MD` | 8 | |
  | with `/G4`, `/G5`, `/GX`, `/Gs`, `/Op`, `/Ob0` or `/Zp4` | 4 | no trace in the code |
  | with `/Gz` | 30 | |
  | with `/Oa` | 37 | |
  | with `/Ob2` | 52 | |
  | with `/G6` or `/Oy-` | 96 | |
  | `/O1` | 119 | |

  `/Gy` also shows in the program: LINK folded operator delete into `free` and dropped single functions out of the middle of an
  object, and it does both only with sections that hold one function.
- **The names of the functions** are the maker's, from the exports of its DLLs, from its static library of 1996 and from the
  decompilation of LEGO Island, which was linked with an older one. For 28 functions no version has a name; theirs are ours (below).

### The number of declarations

Visual C++ 5.0 gives every name a number in the order in which it meets them, from the first line of the first header on. Where
it has to choose between two operands that are otherwise equal, the number decides, so a function can come out in two forms that
differ in the order of two instructions, and which one it is turns with the number of names in front of it. Measured with empty
declarations put in front of a file, the form changes with a period of 512:

- `shi_commit` and `shi_decommit` (`syswin32.c`) are both exact for about half of all numbers;
- `_shi_initPageVariable`, `shi_allocSmallSize` and `_shi_resizeExternal` (`heap.c`) are exact together for about one number in
  twenty.

So the bytes of the program say how many names the maker's files had in front of these functions, modulo 512, and nothing more.
Three things of this folder decide the number, and with all three every one of these five is exact:

1. `shi.h` defines `WIN32_LEAN_AND_MEAN` in front of `windows.h`, which leaves out about 14,000 names. Without it
   `_shi_initPageVariable` is not exact.
2. `smartheap.h` declares all functions that the DLLs export, the debugging ones too: 139 names more than without it. Without
   the debugging ones `_shi_initPageVariable`, `_shi_resizeExternal`, `shi_commit` and `shi_decommit` are not exact.
3. The seven dropped functions of `heap.c` stand at their places. Without them `shi_allocSmallSize` and `_shi_resizeExternal`
   are not exact; `shi_allocSmall` alone decides the first.

Each of the three is what a library of that time would have: a lean `windows.h`, its public header in front of its own code, and
the functions that the linker dropped. But that the numbers come out is a fit, and it does not prove the single declarations. Any
other set of declarations with the same number would give the same bytes.

## What is ours

- All types, fields, constants and macros, and the names of parameters and locals. `_SHI_Pool` alone is the maker's: it stands in
  the decorated name of `shi_New`.
- In a function with `__try`, Visual C++ 5.0 orders the locals in the frame by a hash of their names. Some names of locals in
  `syswin32.c` and `error.c` are therefore chosen among those that fit.
- The names of these 28 functions, for which no version of the library has one:
  - `heap.c`: `shi_addPages`, `shi_initPageSmallSize`, `shi_freeNothing`, `shi_allocSmallSize`, `shi_freeSmallSize`;
  - `info.c`: `shi_walkPoolSmallSize`;
  - `syswin32.c`: `shi_commitOrReserve`, `shi_decommitAndRelease`, `shi_commit`, `shi_decommit`, `shi_release`, `shi_getPageSize`,
    `shi_registerRegion`;
  - `pool.c`: `shi_attachPool`;
  - `region.c`: `shi_addFreeSegment`, `shi_addExtent`, `shi_removeFreeSegment`, `shi_removeExtent`, `shi_initRegion`,
    `shi_growRegion`, `shi_addRegion`, `shi_trimFreeSegments`, `shi_decommitSegment`, `shi_commitSegment`, `shi_releaseSegment`,
    `shi_resizeRegion`, `shi_initPoolRegion`;
  - `check.c`: `shi_checkBlocks`, `shi_validateFreeListsSmallSize`.

  And of three dropped ones: `shi_sysReallocNear`, `_shi_closePoolInitMutex`, `_shi_isTaskRegistered`.
- `shi_new.cpp` as the name of the seventh file. Older versions have its function in `shnew`.
- `VA(...)` and `DATA_AT(...)` above a definition are the claims of this project: the address in the program. They compile to
  nothing.
- A few statements are written as they are only because the compiler gives the program's bytes for them. A comment says so there.
