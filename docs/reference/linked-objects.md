# Objects by compiler

LINK writes into the Rich header of a program how many objects it met of each compiler. It counts an object also when it drops all
of its functions, so the header shows library code that nothing else in the program shows. `homm4 link-diff` prints the lines that
differ between Complete and our link.

"Ours" is what LINK reads since 25 December 2026, counted by a model of its search through the libraries. The model gives the
image of that day exactly: every count, the 187 imports in their order, and every place in the import tables. The other versions
are those of [retail-versions.md](retail-versions.md): 1.0 is the Russian one, 1.1 the Simplified Chinese one, whose localizer
compiled a part of it with Visual C++ 6.0 as it was released.

| Compiler | 1.0 | 1.1 | 2.2 | Complete | Ours | Missing | What these objects are |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 11/8966 | 590 | 382 | 637 | 643 | 643 | | the game's C++, Service Pack 5 |
| 11/8168 | | 235 | | | | | the same, compiled by the localizer |
| 10/8966 | 1 | 1 | 8 | 9 | 9 | | C files of the game's project |
| 10/8447 | 11 | 11 | 13 | 13 | 13 | | zlib |
| 10/8047, 10/8168 | 156 | 156 | 154 | 154 | 154 | | the runtime in C |
| 11/8047 | 27 | | 27 | 27 | 27 | | the runtime in C++; 1.1 has it among 11/8168 |
| 14/7299 | 35 | 35 | 35 | 35 | 35 | | the runtime in assembler |
| 12/7291 | 5 | 5 | 6 | 6 | 6 | | a second name of a runtime function, as all of `OLDNAMES.LIB` |
| 0/0 | 18 | 18 | 18 | 18 | 18 | | without a compiler: SmartHeap |
| 1/0 | 176 | 186 | 204 | 204 | 204 | | one for each imported function |
| 4/8447 | 22 | 22 | 22 | 22 | 22 | | the import libraries of Bink and Miles |
| 19/8034 | 13 | 13 | 17 | 17 | 17 | | the import libraries of Windows |
| 37/8755 | 5 | 5 | 5 | 5 | 5 | | the import libraries of DirectX |
| 29/8830 | 1 | 1 | 1 | 1 | 1 | | the identifiers of DirectX 8 |
| 48/9044 | 1 | 1 | 1 | 1 | 1 | | one object of Miles |
| 6/1735, 6/1720 | 1 | 1 | 1 | 1 | 1 | | the resources |
| together | 1,062 | 1,072 | 1,149 | 1,156 | 1,156 | | |

What follows from the lines that are missing:

- **All C++ files are there.** What our link lacked was C, names that only dropped functions use, and SmartHeap's division.
- **Nine C files, two for SmartHeap and probably seven of GameSpy.** Seven came between 1.1 (July 2002) and 2.2 (9 October 2002),
  together with the data of the GameSpy library. Three of them hold its initialized data. The other four left at most .bss. The
  Traditional Chinese 3.0, which its localizer compiled with Visual C++ 6.0 as it was released, has no object of 10/8966. So they
  seem to be source files in the project and not a finished library.
- **The two for SmartHeap** are `smart_heap_first.c` and `smart_heap.c`. Each leaves a pointer in .data to the first variable of
  SmartHeap (0xa88f44). Every version has one in front of the data of the first unit (0xa49630), as every version has the one C
  object. Complete alone has a second one, between `skill_set` and `sorted_clip_list` (0xa81d80), as it alone has the ninth
  object. The map of 2002 has a variable `SmartHeap_malloc` in haw32m.lib. Naming it makes LINK take `malloc` and `new` from there
  and not from the runtime.
- **What GameSpy's files called** still shows. LIBCMT's `strncpy`, `_strdup`, `tolower`, `strchr` and `clock` stand together in
  front of the program's start, so the C files were the first to name them. `clock` brings `__inittime` (0x8e394c), which only the
  table of initializers names, `__alldiv` (0x8e1850) and the import `GetSystemTimeAsFileTime`; 1.0 and 1.1 have none of this. 13
  names of WSOCK32 and two of KERNEL32 were met and dropped behind the last C++ object. GameSpy's published kit of about that
  time, compiled with our compiler, names ten of the 13 and both of KERNEL32: `GetTickCount` and `QueryPerformanceCounter`, which
  the program does not import.
- **Which seven files** is known for three, by their data: `gqueryreporting.c`, `md5c.c` and `nonport.c`, in this order. They have
  24, 10 and 13 functions, all dropped. For the other four, 115 published files were compiled with our compiler and held against
  what the program shows: nothing of the four is in .data, together they have 1,809 to 1,820 bytes of .bss, the runtime's
  functions that they name stand no later than `clock`, one more object of the runtime was dropped, and three more names of WSOCK32.
  LINK must find every name, also those in functions that it drops, so the seven files need no other of the library.
  - **No set fits.** 866 sets of four are closed in this way, and none shows all of it. So one of the files is a version that
    is not published, or the two C++ units named and hold some of it themselves.
  - `gstats.c` is out: it names `strncmp`, whose object stands much later (0x8ec070), and has pointers in .data. `gserverlist.c` is
    out for the same reasons, and it needs five files where four are missing, although it has the three names of WSOCK32.
  - `darray.c` and `hashtable.c` fit: `qsort` is all that they add to the runtime, and the program has no `qsort`. Not proven.
  - `gcdkeyc.c` and `gcdkeys.c` are possible: the first needs MD5, which must have a reader, and the second has .bss of about the
    right size, 1,708 bytes. The published version is younger and has a socket of -1 in .data. Not proven.
  - `tolower` is only named where keys are hashed (`gserver.c`, `gbucket.c`, the chat), never beside the CD keys.
- **Five aliases in every version, a sixth with GameSpy.** `stricmp`, `strnicmp`, `memicmp`, `chdir` and `getcwd`: the map of 2002
  lists the last two under both spellings, at one address. `t_directory_changer` in directory_changer.h is the only place that
  calls both, and has them without the underscore now. The copy of that class in `dialog_file` must keep it: LINK finds the
  runtime's object one round later through an alias, and then `chdir`'s and `getcwd`'s stand behind where they are.
- **Four further imports** are named by dropped functions of the game: `GetExitCodeThread` (`t_thread::get_exit_code`),
  `ShowCursor` (`set_hardware_cursor_visible`), `AIL_set_redist_directory` (`t_mp3_stream::initialize_miles`), and one of ole32,
  probably `CoUninitialize`. Of the names of ole32 in 1.0 it is the only one that Complete does not import. There CommSession
  called it, and Complete has `CoInitializeEx` in `initialize_platform`. So we have it in the counterpart, `shut_down` of
  `windows_game`, which stands in the map of 2002 and is called by nobody.
- `FormatMessage` and `LocalFree` in the map of 2002 are no trace of this: the debug build called them in `register_window_class`,
  whose code in Complete has no room for them.
- **SmartHeap named two of KERNEL32** in functions that were dropped, `HeapReAlloc` and one more: they stand in front of
  `FindClose`, and the runtime's `sbheap`, which names `HeapReAlloc` with us, stands far behind.

What of all this is a placeholder stands in [levers.md](../cleanup/levers.md#placeholders-of-the-link).

## SmartHeap's objects

The Rich header counts 18. In the program their bytes stand in a row (0x8d98a0 to 0x8df7b0), without a mark between two objects, but the
order of the functions says something.
LINK goes through its list of open names and takes the object that has a name; what that object needs goes to the end of the list. The
first C object names `SmartHeap_malloc`, then the game names, in this order, operator delete and new, `MemInitDefaultPool`,
`MemDefaultPool`, `MemPoolShrink`, `MemPoolSize`, `free`, `malloc` and `calloc`:

```
 list      SmartHeap_malloc  delete, new  MemInitDefaultPool  MemPoolShrink       MemPoolSize        free          what these need, ...
 object    1                 2            3                   4                   5                  6 to 11       12 to 18
 .text     none              8d98a0       8d98c0              8d9930 to 8db3d0    8db3d0 to 8dbc50   8dbc50 ...    8dbf70 ... 8df7b0
```

- Nothing can stand between the objects of two neighbours of the list. So all from `MemPoolShrink` to `MemPoolSize` is one object, and all
  from there to `malloc` another.
- **The first object has only data**: `SmartHeap_malloc`, 1, and a table of twelve functions (0xa88f48). In the map of 2002
  `shmalimp.obj` has the same twelve in the same order, from `__imp__malloc` to `__imp___heapmin`. That names seven functions that had
  no name: `_expand`, `_heapadd`, `_heapchk`, `_heapset`, `_heapwalk`, `_heapused` and `_heapmin`.
- **An object names what it needs function by function, the last new name of each first**, as our compiler does in C. The imports show
  it: `OpenMutexA`, `MapViewOfFileEx`, `UnmapViewOfFile`, `MapViewOfFile`, `OpenFileMappingA` stand in KERNEL32's table, and the function
  at 0x8dc400 calls them the other way round.
- With this rule, and no other help, LINK takes our 18 objects in the order of the program, and the imports and the runtime come out in
  the order of the program too. A small program linked with them has the original's bytes from 0x8d98a0 to 0x8df7b0.
- **Where one ends is not known, the cuts are chosen**, but there is little room. Of all ways to cut between the functions that keep
  this order, none that we found has more than 19 objects (400 searches from random starts, each ended at 19). So 18 means that almost
  every object that can be one is one. In front of 0x8d98c0, 0x8d9930, 0x8dbda0, 0x8dbed0, 0x8dbef0, 0x8dbf00 and 0x8df720 all these 400
  have a cut. The others can stand a few functions earlier or later; ours follow the data that functions share.
- An object that left nothing in the program would count too. Then there would be fewer cuts.

## What the libraries dropped

- **zlib is complete.** Its 13 objects have 71 functions, each in a section of its own, and none of the map of 2002 is missing.
  LINK dropped 13 of them, in the original and with us.
- **The runtime** comes in whole objects from the same libraries, so its dropped functions are there, too. Open is only the one
  object of GameSpy above. We name `qsort`, which has three functions and which the published
  `darray.c` calls. The objects by compiler and the order of the runtime's objects are the original's with it, but they are with
  `strlwr`, too, which has one function.
- **SmartHeap's stand-in lacks its dropped functions.** That there were some is a conclusion: something names each of the 142
  functions in the program, and no code stands between them that nothing reaches. Objects that LINK takes as a whole would have
  left some. How many is not known: the published interface of version 5.0 has 57 functions, and 42 of them are not in the
  program, but a part of those stood in objects that LINK never took, and the inner functions are not in that count.
- **GameSpy and SmartHeap together lack about 222 functions**, 15 more or fewer. LINK looks for equal functions along a list, and its
  [choices](../matching/README.md#what-the-choice-among-equal-functions-says) show how long the list was: behind the middle the original has one block that is longer than ours by that number, with
  SmartHeap's 142 functions of the program already in place. The block holds GameSpy's functions and the ones that LINK dropped from
  SmartHeap, and nothing in it separates the two. If GameSpy's seven files have 47 to 110 functions, SmartHeap lost 175 to 112.

## The header

The checksum of the Rich header is made of the stub and of the counts. It decides how many zeros follow, and so where the PE
header stands: 0x118 in the original. With the counts above it is the original's, 0xac559d62. The line 0/0 does not go into it.
