# SmartHeap 6.01

The game links SmartHeap statically, the memory library of MicroQuill, later of Compuware: `malloc`, `free` and operator new of
the game come from it. The program names the version itself, in the text `SmartHeap601MutexMovShrName`.

The sources here are **reconstructed** from the machine code of the program, by the people of this project. One file stands for
each object of the maker's static library. Visual C++ 5.0, as it was released in 1997, compiles them, LIB makes `haw32m.lib` of
the objects, and LINK takes the library as it took the maker's: `compiler = "msvc5.0-rtm"` and `flags = "smartheap_ox_gy_mt"` in
`config/units.toml`.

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

All 141 functions that the program has of SmartHeap, and all of its data: `.data`, `.rdata` and `.bss` of the 18 objects have the original's contents and order.

| # | File | Functions | Exact | Dropped, in the source | Dropped, only named | What it does |
|--:|---|--:|--:|--:|--:|---|
| 1 | `shmaljmp.c` | | | | | the mark that `malloc` is SmartHeap's, and the table of the C functions |
| 2 | `shnew.cpp` | 1 | 1 | 1 | | operator new and delete |
| 3 | `defpool.c` | 1 | 1 | | 1 | the pool that `malloc` and operator new use |
| 4 | `heap.c` | 31 | 31 | 7 | | blocks: taken from the pages of a pool, given back, changed in size |
| 5 | `info.c` | 10 | 10 | | 7 | the size of a pool and the walk through its blocks |
| 6 | `shmalloc.c` | 12 | 12 | | | `malloc` and its family |
| 7 | `shi_new.cpp` | 1 | 1 | | | what operator new calls; the maker's name of the file is not known |
| 8 | `syswin32.c` | 38 | 38 | 2 | 1 | memory, locks and shared pools, as Windows gives them |
| 9 | `pool.c` | 7 | 7 | 1 | 14 | pools: how they begin and end, and their settings |
| 10 to 12 | `defsizfs.c`, `defpagsz.c`, `defflags.c` | | | | | one default each of the default pool |
| 13 | `task.c` | 4 | 4 | | 4 | the pools of the program and the threads that report an error |
| 14 | `error.c` | 5 | 5 | | 1 | the error handler |
| 15 | `region.c` | 20 | 20 | | 5 | the memory that comes from Windows, cut into segments |
| 16 | `shnewhnd.cpp` | 1 | 1 | | | the handler of operator new |
| 17 | `check.c` | 9 | 9 | | | looks for damage in a pool and around a block |
| 18 | `iowinapi.c` | 1 | 1 | | | the message box of an error |
| | | 141 | 141 | 11 | 33 | |

"Exact" is: the section of the function has the program's bytes but for the fields that LINK fills in.
`homm4 build --fast heap` and so on compare them, and `homm4 link-diff` shows that the fields lead to the right places.

### The campaign editor

The editor shares 140 functions with the game. SmartHeap has a library of its own for programs with MFC, which LINK
searches first, and `shi_new.cpp` with `SHI_MFC` is its one object there: what operator new calls, which throws
`CMemoryException` when neither handler can provide memory where the game returns a null pointer, MFC's two handlers, and
`SmartHeap_new`, the second variable that the editor's own files name (`src/campaign_editor/stdafx.cpp`). That the three
functions are one object shows in the program: they stand together in front of operator new, although the editor names operator
delete first; each is filled up with `nop`, as by VC5; the mark stands in front of `SmartHeap_malloc`; and the Rich header has
no further object of VC6. The name of the library is ours; the variable's is that of
SmartHeap's published header. The editor also shows one more dropped function, `shi_sysYield` in `syswin32.c`, by its import
`Sleep`. The game's library has it as well, but the game's own code names `Sleep` first, and its source here waits for the next
writing of the game's forced link. See [the editor's libraries](../../docs/reference/editor-libraries.md).

### Exact, but not proven

The bytes prove what a function does, and seldom how its author wrote it. For two functions the spelling took thousands of trials, so
here is what is known of them:

- **`_shi_sysAllocPool1`** (`region.c`) finds a free segment and cuts off what is too much. The compiler gives a register to the value
  that counts most, and `ring` and the rounded length are close. The length loses a little for every block of code that it only lives
  through. So it takes all of these together to get the original's registers: the call that gives memory back has a variable for its
  answer, a missing extent is grown in a `? :`, the length is rounded a second time inside of `min`, and what was committed is read
  into two variables. The first three are ordinary code. The two variables, `kept` and `committed`, are chosen for the match.
- **Version 6.02** has the same function, compiled with Visual C++ 6. There the segment is read first, then what is committed of it,
  and both are written plainly; with these three lines our text gives 6.02's code byte for byte, but for the limit on a pool's
  memory that 6.02 added. In 6.01 what is committed is read first. None of 3,744 texts that begin with the segment gives its code.
- **`_shi_initPageHeaders`** (`heap.c`) depends on [the number of declarations](#the-number-of-declarations) in front of it.

What a macro of a debug build may leave behind has no effect on either: tests with an empty body, values that nobody reads,
`do ... while (0)`, unused labels. The compiler drops all of it before it gives out the registers.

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
- **The compiler is Visual C++ 5.0 as it was released**, the one of the disc of February 1997, and no service pack. Visual C++ 6.0
  writes its number into every object, and the Rich header would count these 18 under it. Each function is filled up to 16 bytes with
  `nop` inside of its section, where LINK fills with `int 3`. And one function tells the release from the service packs: the compiler
  of service pack 3 (C2 11.00.7303) gives every variable that lives in a register and is used behind a `__try` with `__finally` a
  place in the frame, writes it there in front of the `__try` and reads it back at the head of the handler, whatever the function
  looks like; the release compiler does neither, and `_shi_invokeErrorHandler1` in the program has two such variables and does
  neither. With the release compiler that function is exact, and no other function changes. Service packs 1 and 2 were not tried.
- **The flags are `/Ox /Gy`.** All 18 files were compiled with each of these, and the functions that are not exact counted. This was
  measured with the compiler of service pack 3, where one function more was open:

  | Flags | Not exact | |
  |---|--:|---|
  | `/Ox /Gy /MT` | 4 | the four that were open then |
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

- `shi_commit` and `shi_decommit` (`syswin32.c`) are both exact for about half of all numbers, and so is `_shi_initPageHeaders`
  (`heap.c`);
- `_shi_initPageVariable`, `shi_allocSmallSize` and `_shi_resizeExternal` (`heap.c`) are exact together for about one number in
  twenty;
- all four of `heap.c` are exact together for about eight numbers of the 512.

A variable, a function, a type, a tag, an enumerator and a named parameter count one each, also a parameter whose name was there
before. Macros, fields and parameters without a name do not count.

Why it decides anything can be read in the compiler. It sorts the two sides of an addition: first the one that needs more registers,
then the one with more variables in it, then the one with the larger hash, and the hash of a variable is its number. A conversion
such as `(unsigned short)before` is one variable, as `before` is, so in `before + (unsigned short)before` the hash decides, and with
it bit 8 of the number of `before`. A mask such as `before & 0xffff` always goes first. `_shi_initPageHeaders` adds the low
word to `before` twice, and the program has the two orders, so it was most likely written in two ways: a mask in the first sum, a conversion in the
second.

So the bytes of the program say how many names the maker's files had in front of these functions, modulo 512, and nothing more.
Four things of this folder decide the number, and with all four every one of these six is exact:

1. `shi.h` defines `WIN32_LEAN_AND_MEAN` in front of `windows.h`, which leaves out about 14,000 names. Without it
   `_shi_initPageVariable` is not exact.
2. `smartheap.h` declares all functions that the DLLs export, the debugging ones too. Without
   the debugging ones `_shi_initPageVariable`, `_shi_resizeExternal`, `shi_commit` and `shi_decommit` are not exact.
3. The seven dropped functions of `heap.c` stand at their places. Without them `shi_allocSmallSize` and `_shi_resizeExternal`
   are not exact; `shi_allocSmall` alone decides the first.
4. Seven of the debugging functions in `smartheap.h` have parameters without names. With names there are 18 more, and
   `_shi_initPageHeaders` is not exact.

The first three are what a library of that time would have: a lean `windows.h`, its public header in front of its own code, and
the functions that the linker dropped. The fourth is only chosen so that the number comes out. But that the numbers come out is a fit, and it does not prove the single declarations. Any
other set of declarations with the same number would give the same bytes.

## What is ours

- All types, fields, constants and macros, and the names of parameters and locals. `_SHI_Pool` alone is the maker's: it stands in
  the decorated name of `shi_New`.
- In a function with `__try`, Visual C++ 5.0 orders the locals in the frame by a hash of their names. Some names of locals in
  `syswin32.c` and `error.c` are therefore chosen among those that fit. The order of the declarations and a start value at a
  declaration count there, too: `_shi_invokeErrorHandler1` is exact with `int mov_lock_count = 0;`, a value that nothing reads.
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
