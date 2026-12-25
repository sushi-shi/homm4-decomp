# Objects by compiler

LINK writes into the Rich header of a program how many objects it met of each compiler. It counts an object also when it drops all
of its functions, so the header shows library code that nothing else in the program shows. `homm4 link-diff` prints the lines that
differ between Complete and our link.

"Ours" was linked on 25 December 2026. The other versions are those of
[retail-versions.md](retail-versions.md): 1.0 is the Russian one, 1.1 the Simplified Chinese one, whose localizer compiled a
part of it with Visual C++ 6.0 as it was released.

| Compiler | 1.0 | 1.1 | 2.2 | Complete | Ours | Missing | What these objects are |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 11/8966 | 590 | 382 | 637 | 643 | 643 | | the game's C++, Service Pack 5 |
| 11/8168 | | 235 | | | | | the same, compiled by the localizer |
| 10/8966 | 1 | 1 | 8 | 9 | 3 | **6** | C files of the game's project |
| 10/8447 | 11 | 11 | 13 | 13 | 13 | | zlib |
| 10/8047, 10/8168 | 156 | 156 | 154 | 154 | 153 | **1** | the runtime in C |
| 11/8047 | 27 | | 27 | 27 | 27 | | the runtime in C++; 1.1 has it among 11/8168 |
| 14/7299 | 35 | 35 | 35 | 35 | 35 | | the runtime in assembler |
| 12/7291 | 5 | 5 | 6 | 6 | 3 | **3** | a second name of a runtime function, as all of `OLDNAMES.LIB` |
| 0/0 | 18 | 18 | 18 | 18 | 2 | 16 | without a compiler: SmartHeap, which is one object in ours, and the one that names five functions |
| 1/0 | 176 | 186 | 204 | 204 | 187 | **17** | one for each imported function |
| 4/8447 | 22 | 22 | 22 | 22 | 22 | | the import libraries of Bink and Miles |
| 19/8034 | 13 | 13 | 17 | 17 | 17 | | the import libraries of Windows |
| 37/8755 | 5 | 5 | 5 | 5 | 5 | | the import libraries of DirectX |
| 29/8830 | 1 | 1 | 1 | 1 | 1 | | the identifiers of DirectX 8 |
| 48/9044 | 1 | 1 | 1 | 1 | 1 | | one object of Miles |
| 6/1735, 6/1720 | 1 | 1 | 1 | 1 | 1 | | the resources |
| together | 1,062 | 1,072 | 1,149 | 1,156 | 1,113 | 43 | |

What follows from the lines that are missing:

- **All C++ files are there.** What is missing of the game's project is C.
- **Nine C files, probably seven of GameSpy and two for SmartHeap.** One is in every version, also in the Traditional Chinese 1.x,
  which another compiler made (48/9044, 2 instead of 1). Seven came between 1.1 (July 2002) and 2.2 (9 October 2002), together with
  the data of the GameSpy library. Three of them hold its initialized data, which `src/game/gamespy_*.c` now supplies; what the
  others have in .bss is in [gaps.tsv](../../config/retail/gaps.tsv). The ninth came after 2.2. The Traditional Chinese 3.0, which
  its localizer compiled with Visual C++ 6.0 as it was released, has no object of 10/8966. So they seem to be source files in the
  project and not a finished library.
- **The two that are not GameSpy's** go with a pointer in .data to a variable of SmartHeap, which its functions set to 1 when they
  make a pool (0xa88f44). Nothing names the pointers. Every version has one in front of the data of the first unit (0xa49630), as
  every version has the one C object. Complete alone has a second one, between `skill_set` and `sorted_clip_list` (0xa81d80), as it
  alone has the ninth object. A small C file that only names SmartHeap, so that LINK takes its `malloc` and `new` and not those of
  the runtime, would leave just that. The name of the file is not known. We have none of the two.
- **Someone called `clock()`** in a function that was dropped. The program has `__inittime` (0x8e394c), which only the table of
  initializers names, and `__alldiv` (0x8e1850), which nothing names. The first belongs to the object of `clock`, the second divides
  its result. `__inittime` is the only user of the import `GetSystemTimeAsFileTime`. 1.0 and 1.1 have none of this. Ours has it by the
  object of five names that is described below.
- **19 further imports** are named by dropped functions only, so the import table does not have them: 13 of WSOCK32, 3 of KERNEL32,
  one each of USER32, ole32 and mss32. Three are known: `GetExitCodeThread` (`t_thread::get_exit_code`), `ShowCursor`
  (`set_hardware_cursor_visible`) and `AIL_set_redist_directory` (`t_mp3_stream::initialize_miles`), and our source names them.
  WSOCK32's 13 fit GameSpy: they can all stand behind the nine of `network_manager`. The runtime names 7 more of KERNEL32, one more
  than with us.
- In the code the missing objects cost only `__inittime` and `__alldiv`, 0x35 and 0xaa bytes. `homm4 link` gets these by an object that
  names `strncpy`, `_strdup`, `tolower`, `strchr` and `clock` and holds nothing else: LIBCMT's five objects stand together in front
  of the program's start, so the missing objects were the first to name them. In the data they are the gap in .bss.
