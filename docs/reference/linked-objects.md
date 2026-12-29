# Objects by compiler

LINK writes into the Rich header of a program how many objects it met of each compiler. It counts an object also when it drops all
of its functions, so the header shows library code that nothing else in the program shows. `homm4 link-diff` prints the lines that
differ between Complete and our link.

"Ours" is what LINK reads since 25 December 2026, counted by a model of its search through the libraries. The model gives the
image of that day exactly: every count, the 187 imports in their order, and every place in the import tables. The other versions
are those of [retail-versions.md](retail-versions.md): 1.0 is the Russian one, 1.1 the Simplified Chinese one, whose localizer
compiled a part of it with Visual C++ 6.0 as it was released, and 1.3 the English one. 2.0 has the numbers of 2.2.

| Compiler | 1.0 | 1.1 | 1.3 | 2.2 | Complete | Ours | Missing | What these objects are |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 11/8966 | 590 | 382 | 600 | 637 | 643 | 643 | | the game's C++, Service Pack 5 |
| 11/8168 | | 235 | | | | | | the same, compiled by the localizer |
| 10/8966 | 1 | 1 | 8 | 8 | 9 | 9 | | C files of the game's project |
| 10/8447 | 11 | 11 | 11 | 13 | 13 | 13 | | zlib |
| 10/8047, 10/8168 | 156 | 156 | 158 | 154 | 154 | 154 | | the runtime in C |
| 11/8047 | 27 | | 27 | 27 | 27 | 27 | | the runtime in C++; 1.1 has it among 11/8168 |
| 14/7299 | 35 | 35 | 35 | 35 | 35 | 35 | | the runtime in assembler |
| 12/7291 | 5 | 5 | 6 | 6 | 6 | 6 | | a second name of a runtime function, as all of `OLDNAMES.LIB` |
| 0/0 | 18 | 18 | 18 | 18 | 18 | 18 | | without a compiler: SmartHeap |
| 1/0 | 176 | 186 | 200 | 204 | 204 | 204 | | one for each imported function |
| 4/8447 | 22 | 22 | 22 | 22 | 22 | 22 | | the import libraries of Bink and Miles |
| 19/8034 | 13 | 13 | 15 | 17 | 17 | 17 | | the import libraries of Windows |
| 37/8755 | 5 | 5 | 5 | 5 | 5 | 5 | | the import libraries of DirectX |
| 29/8830 | 1 | 1 | 1 | 1 | 1 | 1 | | the identifiers of DirectX 8 |
| 48/9044 | 1 | 1 | 1 | 1 | 1 | 1 | | one object of Miles, [reconstructed](../../vendor/miles-6.1c/README.md) |
| 6/1735, 6/1720 | 1 | 1 | 1 | 1 | 1 | 1 | | the resources |
| together | 1,062 | 1,072 | 1,108 | 1,149 | 1,156 | 1,156 | | |

What follows from the lines that are missing:

- **All C++ files are there.** What our link lacked was C, names that only dropped functions use, and SmartHeap's division.
- **Nine C files, two for SmartHeap and probably seven of GameSpy.** Seven came with 1.3 (13 May 2002), together with the data of the
  GameSpy library and with the two C++ files `unit_4d3e30` and `unit_4d3e50`. Three of the seven hold the initialized data, which has not
  changed up to Complete. The other four left at most .bss. The Traditional Chinese 3.0, which its localizer compiled with Visual C++ 6.0 as
  it was released, has no object of 10/8966. So they seem to be source files in the project and not a finished library.
- **The two for SmartHeap** are `smart_heap_first.c` and `smart_heap.c`. Each leaves a pointer in .data to the first variable of SmartHeap
  (0xa88f44). Every version has one in front of the data of the first unit (0xa49630), as every version has the one C object. The programs
  of the two expansions have a second one, between `skill_set` and `sorted_clip_list` (0xa81d80), and with it the ninth object: The
  Gathering Storm since its first version, 2.0 of 9 September 2002. The game without an expansion has only eight up to 2.2. The map of 2002
  has a variable `SmartHeap_malloc` in haw32m.lib. Naming it makes LINK take `malloc` and `new` from there and not from the runtime.
- **What GameSpy's files called** still shows. LIBCMT's `strncpy`, `_strdup`, `tolower`, `strchr` and `clock` stand together in
  front of the program's start, so the C files were the first to name them. `clock` brings `__inittime` (0x8e394c), which only the
  table of initializers names, `__alldiv` (0x8e1850) and the import `GetSystemTimeAsFileTime`; 1.0 and 1.1 have none of this, 1.3 has it. 13
  names of WSOCK32 and two of KERNEL32 were met and dropped behind the last C++ object. GameSpy's published kit of about that
  time, compiled with our compiler, names ten of the 13 and both of KERNEL32: `GetTickCount` and `QueryPerformanceCounter`, which
  the program does not import. The functions of the three certain files name nothing else that is new to LINK, so with them it loads
  the same members of all libraries, and those of the runtime in the same order.
- **No version that we have calls the library.** 1.3 has no network game and imports nothing of WSOCK32. In its Russian compile the last
  initializer of the game stands 0x710 bytes in front of zlib's `deflate_stored`, as in 1.0, which has nothing of GameSpy. In 2.0, the first
  version with the network game, the stretch from the last functions of the game to `deflate_stored` is 32 bytes shorter than in 2.2, and
  the data of the library as long as there. The host's dialog of 1.3 has a text `host_game_gamespy_port` beside `host_game_game_port`, so
  the game was probably to answer GameSpy's queries itself. In 2.2 the text is gone, and the game starts GameSpy Arcade instead
  (`launch_gamespy_arcade`).
- **1.3 shows what the library alone brought**, since the network game was not there yet. Against 1.0 LINK met 24 more names of Windows. One
  is imported, `GetSystemTimeAsFileTime`. The other 23 were dropped: the two of KERNEL32 and 21 of WSOCK32, if none came from the ten new
  C++ files. 2.2 met 22 names of WSOCK32: the 13 dropped ones and nine that the network game uses. So GameSpy's files name eight of these
  nine, too. The three certain files name ten of the dropped and six of the used ones. The other four files together name three more dropped
  ones, and two of `connect`, `inet_ntoa` and `gethostname`.
- **The server list of the published kit names exactly these five**: `gserverlist.c` has `connect`, `send`, `recv` and `__WSAFDIsSet`,
  `gserver.c` has `inet_ntoa`. With the two tables that they need, `darray.c` and `hashtable.c`, there are seven files, and `tolower` and
  `qsort` have their readers. But every published `gserverlist.c` leaves 24 to 88 bytes of .data, 24 of .rdata and 2,052 or more of .bss,
  and the program has none of the first two and at most 1,820 of the third. So it would be a version that is not published. Other sets of
  files give three and two as well, so this is the best guess and not proven.
- **Which seven files** is known for three, by their data: `gqueryreporting.c`, `md5c.c` and `nonport.c`, in this order. They have
  24, 10 and 13 functions in a version of 2000 whose data the program has, and 27, 10 and 14 in one of May 2002. For the other
  four, published files were compiled with our compiler and held against what the program shows: nothing of the four is in .data,
  together they have 1,821 to 1,824 bytes of .bss (SmartHeap's first variable stands right behind, on a multiple of four), the runtime's functions that they name stand no later than `clock`, one more
  object of the runtime was dropped, and three more names of WSOCK32. LINK must find every name, also those in functions that it
  drops, so the seven files need no other of the library.
  - **No set fits.** 866 sets of four are closed in this way, and none shows all of it. So one of the files is a version that
    is not published, or the two C++ units named and hold some of it themselves.
  - **All their functions are dropped.** Between `windows_game` and zlib the code has room for the two initializers of
    `unit_4d3e30` and `unit_4d3e50` and for nothing else, and none of 417 functions of the versions below stands anywhere in the
    program (82 of them are too short to search for).
  - **Three files are out in every version that we know**, since each leaves data that the program lacks. `gserverlist.c` (2000 to
    2002) has a table of six texts, and since 2001 a second `master.gamespy.com`. `gcdkeys.c` (2001, 2003, 2007) has a socket of -1.
    `gstats.c` has pointers; it also names `strncmp`, whose object stands much later (0x8ec070).
  - `darray.c` and `hashtable.c` fit: `qsort` is all that they add to the runtime, and the program has no `qsort`. Not proven.
  - `gcdkeyc.c` is possible: it has one function and needs MD5, which must have a reader. Not proven.
  - `tolower` is only named where keys are hashed (`gserver.c`, `gbucket.c`, the chat), never beside the CD keys. `gserver.c`
    needs only the two tables and `nonport.c`. With it and `gcdkeyc.c` there are seven files and every name is found, but 1,800
    bytes of .bss, `strncpy` and the three names of WSOCK32 stay open.
  - The versions differ in number: `darray.c` has 17 functions in 2000, 21 in 2001, 22 in 2002 and 24 later, `hashtable.c` 8, 11,
    12 and 12, `gserver.c` 25, 28 and 28. The query's record has 240 bytes, as in the program, up to the changes of June 2001, and
    260 since those of April 2002. So the game's copy is older than its release.
  - On which side of `unit_4d3e30` and `unit_4d3e50` the files stand does not show. The two units have one initializer each and
    no other code, data or .bss of their own, and an initializer is no COMDAT, so LINK's list is the same both ways.
- **Five aliases in every version, a sixth with GameSpy.** `stricmp`, `strnicmp`, `memicmp`, `chdir` and `getcwd`: the map of 2002
  lists the last two under both spellings at one address. The game needs `_chdir` and `_getcwd` in `dialog_file` so that
  LINK loads their runtime objects on the first pass. The [editor link](editor-libraries.md#directory-functions) gives
  the same evidence for the shared `directory_changer.h`. The game's map also requires `chdir` and `getcwd`. The direct
  calls when changing folders in `new_map_dialog` and in `get_current_folder` are our choice of callers for these aliases.
- **Four further imports** are named by dropped functions of the game: `GetExitCodeThread` (`t_thread::get_exit_code`),
  `ShowCursor` (`set_hardware_cursor_visible`), `AIL_set_redist_directory` (`t_mp3_stream::initialize_miles`), and one of ole32,
  probably `CoUninitialize`. Of the names of ole32 in 1.0 it is the only one that Complete does not import. There CommSession
  called it, and Complete has `CoInitializeEx` in `initialize_platform`. So we have it in the counterpart, `shut_down` of
  `windows_game`, which stands in the map of 2002 and is called by nobody.
- `FormatMessage` and `LocalFree` in the map of 2002 are no trace of this: the debug build called them in `register_window_class`,
  whose code in Complete has no room for them.
- **SmartHeap named two of KERNEL32** in functions that were dropped, `HeapReAlloc` and `GetCurrentProcessId`: they stand in front
  of `FindClose`, and the runtime's `sbheap`, which names `HeapReAlloc` with us, stands far behind. Of all dropped functions of
  the library only these two name an import that the program lacks.

What of all this is a placeholder stands in [levers.md](../cleanup/levers.md#placeholders-of-the-link).

## SmartHeap's objects

The Rich header counts 18. In the program their bytes stand in a row (0x8d98a0 to 0x8df7b0), without a mark between two objects.
Other versions of the library say which functions stand in one object, and in which order. And the other editions of the game have
the objects in other orders, where always the same pieces move, never a part of one.
[config/retail/smartheap.tsv](../../config/retail/smartheap.tsv) has the functions, those that LINK dropped among them.

| | object | .text | witness |
|--:|---|---|---|
| 1 | `shmaljmp` | none | `SmartHeap_malloc` and the table of the C functions; the map of 2002 calls it `shmalimp` |
| 2 | `shnew` | 8d98a0 | operator new, equal in every byte |
| 3 | `defpool` | 8d98c0 | `MemInitDefaultPool` |
| 4 | `heap` | 8d9930 | `MemPoolShrink` is its first function, there and here |
| 5 | `info` | 8db3d0 | `MemPoolSize`, then the walk through a pool |
| 6 | `shmalloc` | 8dbc50 | `malloc` to `_heapset`: the same twelve in the same order |
| 7 | not known, `shi_new` in our source | 8dbf00 | one function, what operator new calls. The older versions have it in `shnew` |
| 8 | `syswin32` | 8dbf70 | seven functions are equal in every byte |
| 9 | `pool` | 8dd250 | `MemPoolInit` is its first function |
| 10 to 12 | `defsizfs`, `defpagsz`, `defflags` | none | one default each: 0xffff (0xa89014), 0 (0xad3110) and 0x8000 (0xa89018) |
| 13 | `task` | 8dda40 | the context of a thread |
| 14 | `error` | 8ddb70 | the names of the errors |
| 15 | `region` | 8ddfe0 | pages; only newer versions have it |
| 16 | `shnewhnd` | 8df1a0 | the handler of operator new |
| 17 | `check` | 8df1e0 | the check of a block |
| 18 | `iowinapi` | 8df720 | the message box |

These are 15 with code and 3 with a default, so all 18. LINK goes through its list of open names and takes the object that has a
name; what that object needs goes to the end of the list. That gives the same order:

```
 the game names    SmartHeap_malloc  delete, new  MemInitDefaultPool  MemPoolShrink  MemPoolSize  free
 object            1                 2            3                   4              5            6

 of these need     shnew: 7          defpool: the locks 8, the pool 9, the three defaults 10 to 12          heap and info: 13 to 18
```

- `defpool` names a lock, `MemPoolSetBlockSizeFS` and the defaults of the block size, the page size and the flags, in this order.
  It is the order of these objects in .data and .bss here.
- **An object lists what it needs function by function, and in each function the name first whose first use is last**, so from
  behind, as our compiler does. The imports show it: `OpenMutexA`, `MapViewOfFileEx`, `UnmapViewOfFile`, `MapViewOfFile`,
  `OpenFileMappingA` stand in KERNEL32's table, and the function at 0x8dc400 calls them the other way round. The one at 0x8dbfb0
  uses `VirtualAlloc`, `VirtualLock`, `VirtualQuery` and then the first two again. The table has `VirtualQuery` first, so it is
  the first use that counts. In an older version of the library, from another compiler, it is the last.
- **The other editions agree.** The Russian 1.0 and the campaign editors of 1.0 and of Complete have three other orders. A small
  program that names the entries in the order of each gets all three. The dropped functions belong to it: `task` stands in front of
  `pool` in the Russian 1.0 only because `info` has `MemPoolNext`, which LINK dropped and which names the data of `task`.
- **With this rule, and no other help, LINK takes the 18 objects in the order of the program.** A small program linked with them
  has the original's bytes in .text from 0x8d98a0 to 0x8df7b0 and in .data from 0xa88f44 to 0xa893a0, and the same places in .bss.
- **Each function has a section of its own**, and its compiler filled it up to 16 with 0x90, where LINK would have taken 0xCC.
  LINK folded operator delete into `free` (0x8dbd90). In the Polish 3.0 the copy behind operator new stayed. So both are there,
  and which one stays is a choice among equal functions, as with the game's own.
- **Visual C++ 5.0 compiled it**: its objects have no number of a compiler, and [our source](../../vendor/smartheap-6.01/README.md)
  gives the same bytes with it.
- **The sections have no checksum.** `ret` alone stands at 0x8dda40 in SmartHeap (`_shi_notSMP`) and at 0x40f600 for the game, and
  LINK did not merge them. It compares the checksums first, and an older library of the maker has none. So SmartHeap's functions
  merge only among themselves. 0x8da5c0 is a third `ret`, which only a table of its own object names: a static function.
- The program has 141 functions of SmartHeap. 0x8dde32 is none: it is the block of `__finally` in 0x8ddb70, which calls it.

## What the libraries dropped

- **zlib is complete.** Its 13 objects have 71 functions, each in a section of its own, and none of the map of 2002 is missing.
  LINK dropped 13 of them, in the original and with us.
- **The runtime** comes in whole objects from the same libraries, so its dropped functions are there, too. Open is only the one
  object of GameSpy above. We name `qsort`, which has three functions and which the published
  `darray.c` calls. The objects by compiler and the order of the runtime's objects are the original's with it, but they are with
  `strlwr`, too, which has one function.
- **Eleven of SmartHeap's 44 dropped functions stand in [our source](../../vendor/smartheap-6.01/README.md#what-is-dropped)**, as
  C: operator delete, whose bytes the Polish 3.0 kept, and ten whose bodies say what the maker's DLLs do. The compiler makes their
  sections and LINK drops them again. The other 33 are named in comments, and nothing stands for them in an object: until 26
  December 2026 sections without code did, with the lengths of [config/retail/smartheap.tsv](../../config/retail/smartheap.tsv).
  They stood in the list from which LINK chooses among equal functions, but that list is not the original's with them either, and
  the forced link gives the same image without them.
- **GameSpy's 47 functions of the three certain files are placeholders** of the same kind, in the objects of our C files that hold
  their data. [config/retail/gamespy.tsv](../../config/retail/gamespy.tsv) has their names, lengths and relocations.
- **What a stand-in only names stands in directives, not in a function.** `gamespy_rest_1.c` asks for its nine names with
  `#pragma comment(linker, "/include:NAME")`. LINK looks for them in this order, loads the same 503 members of the libraries as for a
  function that calls them, and drops what nobody uses. Until 26 December 2026 a function of ours called them. It stood in the list of
  equal functions, although the original had none like it, and this one entry changed 124 of 752 choices. So a stand-in must hold no
  function that the original did not have.
- **The front and the back of our list do not balance.** LINK looks for equal functions along a list, and its
  [choices](../matching/README.md#what-the-choice-among-equal-functions-says) show where the original cut that list. The first cut
  lies behind our middle. With the known dropped functions of SmartHeap (44) and GameSpy's three certain files (47) in the list,
  a difference of 138 to 222 entries is left. It is a difference and does not say which side is wrong: these fit about equally well
  - functions that we lack behind the middle, in one piece or spread over it, about 25 of them of 16 bytes,
  - functions of ours in front of the middle that the original did not have there,
  - both. A function that we have in front and the original had behind counts twice.

  So the number is no count of lost functions, neither of GameSpy's nor of SmartHeap's. GameSpy's three certain files have 47 to 51
  functions, five files with the two tables 72 to 85, and seven with `gserver.c` and `gcdkeyc.c` 98 to 114; the choices fit all
  three.
- **The choices do not say where our list is wrong** (tried on 25 and 26 December 2026, with LINK's calculation turned round: which entries
  would give the choices of the original?).
  - Entries at GameSpy's place alone cannot do it. For any number up to 230 none stands out, and a direct search with 60 to 300 invented
    functions gets at most 474 of 753 choices right; chance gives 264, and the same search on shuffled choices up to 402.
  - The calculation works only when the rest of the list is right. In our eleventh image, with 60 functions hidden at one place, it finds
    811 of 882 choices, 636 with two errors elsewhere and 479 with twenty. By that measure our list for Complete has many small errors,
    perhaps a hundred.
  - One correction after the other cannot be judged by the choices either. In a planted case with 20 errors the number of right choices stays
    at chance until nearly the last error is gone: 303, 345, 328, 352, 387, and then 882.
  - So nothing speaks for or against a single function here: neither for one size of GameSpy's part, nor against six writers of actor_sequence,
    adv_actor_model_definition and adv_object_model that 2002 had.
  - It is worth another try after a large correction of the list: a single sharp peak for the unknown number at GameSpy's place, with 0 to 110
    beside the 47, would show that everything else is right.
- **The first cut of the original's sort can be read**, although our list has errors, and the next ones in part (26 December 2026, with
  the list of our twenty-first image). LINK's sort cuts its list at the function in the middle, puts the smaller ones in front of it and
  the larger ones behind it, and goes on with both parts. We looked for the functions at which the original cut, by how many of its
  choices they explain.
  - With the best set of cuts 484 of 752 choices come out right, without cuts given 291.
  - Control 1: the same search on shuffled choices reaches 288, 316 and 306 in three tries.
  - Control 2: with 300 of our own entries hidden and our own choices as the answer, the true cuts give 481 and 493 in two tries.

  | part of the list | the function in its middle | our middle stands in | lead | found by | how sure |
  |---|---|---|---:|---:|---|
  | the whole list | 16 bytes, no relocation | creature_stack | 84 | 10 of 12 | sure |
  | larger than that | 26 bytes, 4 relocations: an exception part | dialog_caravan_initial | 20 | 7 of 12 | very likely |
  | between 26/4 and about 250 bytes | 48 bytes, no relocation | dialog_caravan_view | 33 | 5 of 12 | very likely |
  | between 26/4 and 48/0 | 32 bytes, no relocation | bitmap_layer_cache | 15 | 8 of 12 | likely |
  | larger than 26/4 | about 250 bytes: 254/14, 256/0 and 240/15 fit alike | hero | 1 | | the size only |
  | between 32/0 and 48/0 | 32 to 34 bytes: 33/0, 33/3 and 34/1 fit alike | campaign_file_header | 0 | | the size only |
  | between 48/0 and about 250 bytes | 64 bytes, 1 relocation | hire_hero_dialog | 13 | 1 of 12 | not proven |
  | between 48/0 and 64/1 | 60 to 63 bytes | creature_stack | 3 | | not proven |
  | between 16/0 and 26/4 | 26/4, 16/1 and 21/3 fit alike | adventure_frame | 1 | | not proven |
  | smaller than 16/0, larger than 250 bytes | | | | | not readable |

  26/4 means 26 bytes and 4 relocations. The lead says how much worse the choices fit with the next best function in that place (a
  difference of logarithms of the likelihood). It is taken from the best of 12 independent searches and holds only if the other cuts of that
  search are right. "Found by" counts the searches that had this function in this place. In control 2, where the other cuts were known, every
  function that led by 6 or more was the true one, except one: 160/7 instead of 160/8. Both tries there had the same cuts, so this
  is one example and no rule.

  **Not proven is the place.** The table names the object in which the middle stands in our list. The original had other entries, so its
  middle can stand some hundred entries away. The nearest exception parts of 26 bytes with 4 relocations, for example, stand 130 entries
  before our second middle, in dialog_caravan_creation, and 79 behind it, in abstract_town. A function that is found should bring these
  cuts nearer; that is a test for it, but no search.
- **What stands below the first cut does not depend on GameSpy, and its wrong choices are the order of adjustors** (26 December 2026). When
  the entry in the middle of the list is a 16-byte function without relocation, LINK's sort puts everything shorter in front of it,
  together with the 16-byte functions among the first 2,329 entries. A compiled C function has at least 16 bytes, so no function of GameSpy's
  files comes there, whatever they held. With another entry in the middle the part comes out by chance; that confirms the first cut of
  the table above. Some 50 choices are decided in that part, and the wrong ones among them have one cause each, neither a function too many
  nor one too few. This is measured with a 16-byte function in the middle, as the original had it. Our list has one there with four
  more functions at GameSpy's place and not by itself, so the stock link of today cuts elsewhere and shows none of it:
  - **Our own objects** (5 of 45 wrong: 0x4024d0, 0x40c030, 0x414880, 0x415260, 0x41e590). The cut falls into the adjustors of
    `adv_blacksmith`, which stand as one block for each class. Ours come in the order `t_adv_conservatory`, `t_adv_random_conservatory`,
    `t_adv_blacksmith`; the original has `t_adv_blacksmith` first (0x438770, then 0x438980 and 0x438b90). With these three blocks in the
    original's order and nothing else changed, all 45 are right.
  - **The objects of the exact link** (1 of 52 wrong: 0x50a440). Five
    adjustors of `t_adventure_spell_effect` have no address of their own, because LINK merged them with an equal one: `accept` without
    `const`, `clone`, `get_rect` with a time, `get_shadow_rect` without one, `needs_redrawing`. The table puts them behind the other
    adjustors of the unit. The compiler writes the adjustors of a class in one fixed order (the second block of the same class in that
    object and our own object show it), so a merged one stands inside its block: `accept` without `const` directly behind the one with
    it. With that, all 52 are right. So an adjustor without an address keeps its place in the block of its class, and only whole blocks
    move. The adjustor at 0x50a490 is by that order the one of `get_rect` with a time, not of `get_subimage_rect`; both have the same code.
- **The 16-byte functions show more of the top.** Of their 154 choices 54 to 76 are right in most lists, as chance gives, and 103 to 129 in
  others. Which kind a list is depends on the entries that come to stand in the middle of the parts on the way down, so on how many entries
  each part has, and not on single lengths: with only long functions at GameSpy's place it is the good kind for 0, 7, 8, 11, 12, 79, 80, 93 to 97,
  121 to 136, 205, 206, 217, 218, 273 and 274 of them, and one to three short ones more change two or three of the 154, not half. Most of
  the wrong ones are copies from the back of the list that our sort puts in front of the original's. No other length shows such a step; the
  choices of 16 bytes with one relocation are right less often than chance (9 to 26 of 43). So the top of the original's sort might be
  found part by part with one length as the measure. That was not carried further.
- **The calculation of LINK's choices agrees with the stock LINK**, with entries that we add as well: image 21 with 22 invented functions at
  7 places, and without our own `name_rest_imports`, gave the calculated copy in 752 of 752 groups, those included that are not the
  original's. The 22 were only a test and are not in the repository.
- **A complete list was not found.** The best one with invented entries only has 428 of 752 right. With 27 cuts assumed, which no entry of the
  list makes, it is 613. These two searches were not tried on shuffled choices, so how much of that is mere fitting is not known. The list
  with 428 is cut first at 160/0 and not at 16/0, so it is no support for the table. We stopped there on 26 December 2026; whether a
  complete list exists is open.
- **The order inside the objects is not what is wrong.** With the list of image 23 and the original's order inside each object the search for the
  cuts finds the same first five again, and 485 of 758 choices (lead of all cuts together 168 instead of 161). A list that is right would have
  about 515 and 200, one with 100 to 200 missing entries what we see.
- **How near one gets says little before the end.** Right choices of 752, average of 24 tries, with entries missing at random places:

  | missing entries | 0 | 1 | 2 | 10 | 100 | 400 |
  |---|---:|---:|---:|---:|---:|---:|
  | nothing else known | 752 | 302 | 300 | 285 | 276 | 278 |
  | the 80 largest cuts given | 752 | 622 | 579 | 548 | 529 | 498 |

  So with the cuts there is a slope, but a flat one: it shows whether a whole block is right, not a single function. Where all is right but the
  number of functions at one place, the slope is steep: the true number gives 525 of 758 on average, one more or less 445, three 420, seven 330.
- **How many functions GameSpy's four files had cannot be counted.** Put 0 to 260 functions beside the 47, 60 to 150 random fillings for each number,
  and count the right choices. In the original no number stands out: 354 at 121, then 353, 352, 352. That says little, since the test is
  weak. With 100 hidden there the number stands out in 3 of 4 tries when 2 entries are wrong elsewhere, in 2 of 4 with 5, and in 1 of 4 with 8, 11
  and 16. With 60 hidden it never does, not even with 2 (0 of 20 tries). The shape of the whole curve does not help: with 30 errors elsewhere
  it names the hidden number in 16 of 33 cases, with 90 in 7. So only the right files themselves can show it, with everything else right.
- **The place of what is missing cannot be read, either.** Fillings of 1 to 160 entries at each of 256 borders between objects give at most 363 for the
  original. In two controls (70 and 40 hidden in one piece, 5 and 30 elsewhere) the highest numbers stand at wrong places.
- **No further object of a library is missing.** The table at the top has the original's count in every line: one more object of the runtime, of
  SmartHeap, of DirectX or a second zlib (13 objects) would show there. Open are the functions inside GameSpy's four files, inside the one object
  of the runtime for which we name `qsort`, and those that LINK dropped of SmartHeap's version and of the game's own files.
- **What is surely missing are the [11 functions that 2002 has and we lack](../todos/dropped-functions.md#in-2002-and-not-with-us)**, if Complete
  still had them. As long as they are, no list can give all choices. So they come first, then GameSpy's published files again.
- **Further functions of the game may have left no trace** (an estimate, not proven). Of a function that nothing in the program calls we know
  only from the map of October 2002, so one written later would be missing in our list. By the shares of the older code the 1,783 functions with a
  new name should have 49 such companions, and we know 27. So about 20 are missing; between none and 40 is possible. Two controls: functions
  that the compiler expanded in all callers can be seen, and there the rule gives 76 where we have 64. In units that came between 1.0 and October
  2002 it gives 7 where the map has 4. So the rule rather gives too many.
- **The libraries and the kinds of entry are complete.** LINK's own log of our eleventh image names every choice it made, and our
  calculation gives 882 of 882. With one entry of a library left out it gives 362 to 378. So LINK's list holds sections of code only:
  no strings, tables of virtual functions or type descriptions, and nothing for the 204 imports of Windows' libraries.

## The header

The checksum of the Rich header is made of the stub and of the counts. It decides how many zeros follow, and so where the PE
header stands: 0x118 in the original. With the counts above it is the original's, 0xac559d62. The line 0/0 does not go into it.
