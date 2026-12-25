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
| 0/0 | 18 | 18 | 18 | 18 | 1 | 17 | without a compiler: SmartHeap, which is one object in ours |
| 1/0 | 176 | 186 | 204 | 204 | 204 | | one for each imported function |
| 4/8447 | 22 | 22 | 22 | 22 | 22 | | the import libraries of Bink and Miles |
| 19/8034 | 13 | 13 | 17 | 17 | 17 | | the import libraries of Windows |
| 37/8755 | 5 | 5 | 5 | 5 | 5 | | the import libraries of DirectX |
| 29/8830 | 1 | 1 | 1 | 1 | 1 | | the identifiers of DirectX 8 |
| 48/9044 | 1 | 1 | 1 | 1 | 1 | | one object of Miles |
| 6/1735, 6/1720 | 1 | 1 | 1 | 1 | 1 | | the resources |
| together | 1,062 | 1,072 | 1,149 | 1,156 | 1,139 | 17 | |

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

## The header

The checksum of the Rich header is made of the stub and of the counts. It decides how many zeros follow, and so where the PE
header stands: 0x118 in the original. With the counts above it is the original's, 0xac559d62. The line 0/0 does not go into it. So
as long as SmartHeap is one object, one byte differs: that count.
