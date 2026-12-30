# Building the original, byte for byte

[Source guide](README.md)

You do not need this to build or play the game. The exact build is the proof
that the source is complete: it gives `heroes4.exe` as the original linker
wrote it, byte for byte, and from that the file that GOG sells. It works on
Linux only. The campaign editor has [an exact build](#the-campaign-editor),
too, which is not finished.

## With Nix

```sh
nix run .#exact -- /path/to/heroes4.exe
```

The path is your English GOG executable. The build takes the icon and the
cursor from it and compares the result with it. The command writes to
`build/exact/src/game`:

- `heroes4.exe`, the program as the linker wrote it in December 2002, and
  `heroes4.map`, which says where each function and variable is.
- `heroes4-gog.exe`, the same file with [the changes](#changes-after-the-link)
  that GOG's file has: your executable itself.

The build ends with the comparison, [tools/compare.py](../tools/compare.py).
It prints how many bytes of each section are identical to the original, and
the build fails if a byte of one of the two files differs. You can run the comparison on any `heroes4.exe` that was built from
this source. It compares the bytes at the same place in both files, so one
function of another length moves all that follow.

## The usual build and the exact build

Both compile the same sources with the same options.
The usual build stops there: the linker gets the objects as the compiler wrote
them and is told nothing. Its program is the same game with other bytes. The
exact build adds what the sources do not say:

| | Usual build | Exact build |
| --- | --- | --- |
| Folders and clock | yours | those of the original build: `C:\Work\game`, December 2002 |
| Lines | the files as they are | copies with empty lines, where [a table](../cmake/exact-lines.tsv) asks for them |
| Names in front | counted as the files have them | for 3 files of the game and 2 files of the campaign editor [some more](#what-the-compiler-is-told), as [a table](../cmake/names-in-front.tsv) says |
| Compiler | Visual C++ 6.0 SP5, the one of the game, for everything | also the older ones that the libraries came from: Visual C++ 6.0 SP3 for zlib, Visual C++ 5.0 for [SmartHeap](../vendor/smartheap-6.01/README.md). The one object of Miles gets the signature of its compiler |
| GameSpy's library | left out | a few C files with its data, and its lost functions without code |
| Linker | the linker of Visual C++, which reads the objects of the compiler | a copy of it, which reads copies of some objects: [four tables](#what-the-linker-is-told) are written into them |
| Result | a game that runs | the original file |

## What the compiler is told

The compiler numbers every name that it reads, and the number of a variable
can decide which of two equal loads or registers comes first. So the code of a
few functions depends on how many names the headers in front of them have. The
names of most headers are not known, so ours have another number of them than
the original's had, and no source can say the right one.

Two tables say it, [names-in-front.tsv](../cmake/names-in-front.tsv) for the
game and [another one](../cmake/campaign_editor/names-in-front.tsv) for the
campaign editor: a source, and how many names more the compiler has to count
in front of it. The exact build compiles these sources with a copy of your
`C1XX.DLL`, in the folder `vc6-wine/told` of the build. The copy has another
number in its data, and 25 bytes of ours that add the same number to the
count that comes out of the precompiled header
([names_in_front.py](../tools/heroes4/names_in_front.py)). No name is declared
for it, and the files of the compiler stay as they are.

The usual build is told nothing. So these differ there from the original:
3 functions of the game and 3 functions of the campaign editor.
They have the same source, and a few instructions in them stand in another
order or use another register. The game does the same with and without it.

## What the linker is told

Two things decided bytes of the original that no source says:

- **Which of several equal functions stays.** Of functions with the same code
  the linker keeps one. It takes the first one of a list that it sorts, and
  that sort does not keep the order of equal entries. So one function more or
  fewer anywhere in the program changes the choice everywhere. The original's
  list also held functions that nothing calls and that left no code, among
  them those of GameSpy's library, which we do not have.
- **Where the memory of the compiler lay.** The order of some functions and
  tables inside an object, and one mark in the type information, follow from
  the addresses at which the compiler happened to keep its notes about the
  classes.

The tables in [cmake/exact-link](../cmake/exact-link) list these decisions.
They hold names and numbers, and no byte of the original. The exact build
writes them into copies, in the folder `exact-link` beside the program. The
objects of the build and the files of the compiler stay as they are.

| Table | What it says | How the copy says it |
| --- | --- | --- |
| [fold.tsv](../cmake/exact-link/fold.tsv) | which copy of an equal function the original kept, where the linker by itself keeps another one | the section of that function gets 65,535 as its number of source lines, where the compiler wrote 0 |
| [checksum.tsv](../cmake/exact-link/checksum.tsv) | which of the small functions that correct `this` become one | those get the same number as their checksum: the linker merges only what has the same checksum |
| [order.tsv](../cmake/exact-link/order.tsv) | where a block of functions, strings, tables or type information stands inside its object | the copy of the object has its sections in that order |
| [mark.tsv](../cmake/exact-link/mark.tsv) | which class of an object is called ambiguous in its type information | **one number in the data of the object** is 1 or 5 in the copy |

The first three change numbers and the order in the tables of an object, and
none of its code or data. `mark.tsv` is the one table that changes something
the compiler wrote: one number of four bytes in the type information of a
class. No code and no string changes with it.

The linker is a copy of your `LINK.EXE`, version 6.00.8447, with one change.
Where it sorts its list of functions, the copy calls 126 bytes of ours, which
stand in a new section behind the linker's own three. They sort as the linker
does, with its own comparison, and then move each function of `fold.tsv` in
front of the others of its length. Everything else is the linker's work: it
merges, lays out, pads and fills in the addresses. With empty tables the copy
writes the same file as the linker itself.

A row says what the original has, not why. Each one is an open question to
the source, and a row goes away when the order of a source or of a header is
found. The
[branch of the decompilation](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0)
says how the tables are made and what would shorten each.

## What else is ours

Every function of the game compiles to the machine code of the original in the
exact build. A few things in the source are known to be ours, in both builds:

- **Two blocks of ours** stand under `if (false)` in `t_adventure_ai::do_turn`.
  They make no code, but without them the compiler writes other code for the
  function. What the original had there is not known.
- **Three forms of ours** do the same for a function each: a block in
  `t_adventure_frame::net_send_full_update`, a conversion of an `int` to an
  `int` in `t_abstract_adventure_map::get_screen_point`, and in `set_ready` of
  [dialog_network_setup_player_panel.cpp](../src/game/dialog_network_setup_player_panel.cpp)
  the body of a helper in place of its call. The game does the same with and
  without them.
- **A few includes of ours.** Some files in [src/game](../src/game) read a
  header that they do not need. Its names move what the compiler keeps in
  memory, and the code of one function depends on that. Which names the
  original had in front is not known.

And one thing is missing, which only the exact build replaces: **the network
library of GameSpy**. The original was linked with it but never calls it, so
only some data of it is left. The files `gamespy_*.c` in
[src/game](../src/game) have that data. The lost functions still count while
the linker works: it loads what they name, and they stand in the list from
which it chooses among equal functions. So the exact build puts them into
three of these files without code, by [a table](../cmake/gamespy.tsv) of names
and lengths. Which other files of the library there were is not known.
`gamespy_rest_1.c` stands for them and only names what they called.

## The campaign editor

```sh
nix run .#exact -- /path/to/campaign_editor.exe
```

The path is the English one of GOG. You can name `heroes4.exe` in the same
command, and then both are built. The command writes to
`build/exact/src/campaign_editor`, and it ends with the same comparison: the
program is your file, byte for byte.

The exact build of the editor does the same as that of the game, with
[tables of its own](../cmake/campaign_editor): the folder of its makers was
`C:\Work\campaign_editor`, where the shared files of the game stood as copies,
and it was built in November and December 2002. Two tables more are told to the
linker:

- [turn.tsv](../cmake/campaign_editor/exact-link/turn.tsv). Some equal
  functions lead to other equal ones, and whether the linker makes one of them
  depends on which it meets first. The functions of this table go in front of
  all others of their length, in the order of the table.
- [bss.tsv](../cmake/campaign_editor/exact-link/bss.tsv). The compiler sorts the
  variables without a value of a file by their names, and for a static variable
  in a function it makes a second one whose name has a number. Where a name of
  ours is not the original's, or the number is another one, the variables stand
  in another order. The copy of the object gives these the offsets that they
  have in the original. No code and no data changes with it.

Nobody changed the editor's file after the link, so the build writes no second
one.

Both builds of the editor, the usual one and the exact one, need your
`campaign_editor.exe` as an input. The original was linked with **Objective
Toolkit** and its Foundation Library by Stingray, which are not published and
which this source does not have. The build takes their code and data out of
your file and makes two libraries of it, `ot701.lib` and `sfl103.lib`,
in `build/retail/campaign_editor` or `build/exact/retail/campaign_editor`.
Three tables in [cmake/campaign_editor](../cmake/campaign_editor) say where
each part stands, what its names are and which fields the linker has to fill
in again. They hold no byte of the original either.

The editor's sources read the headers of the same library. They are its maker's
and not in this repository. `tools/editor_headers.py` fetches them with git into
the folder `headers` beside the libraries. No public place has the headers of the
version that the original was built with, so the tool puts them together from two
others: the plain edition of 7.01, and of the Pro edition of 8.02 what the plain
one leaves out. It takes out three lines that 7.01 added. The result is checked
against a checksum in [project.py](../tools/heroes4/project.py).

## Changes after the link

The file that GOG sells is not what the linker wrote. The copy protection of
the discs changed it first and then GOG did. The comparison undoes this, with
[a list of all changes](../cmake/post-link-edits.tsv), and makes the same
changes to the built program for `heroes4-gog.exe`:

| Kind | What was changed |
| --- | --- |
| `gog` | When the resolution changes, the game first tells its main window the new size, as if Windows had sent `WM_SIZE`. The header has a checksum, and a setting that keeps the game on the first processor. The resources were written again, with a manifest. |
| `disc` | SafeDisc left a copy of `strlen`, its name and version, and import tables without hints. |
| `decoy` | 260 calls behind the ends of functions, also by SafeDisc. Nothing reaches them. |

The source has none of these changes.

## Without Nix

Set up [the normal build](../README.md#build-without-nix) first. The compiler
and the linker put times and folder names into the program, and the original
build used three versions of the compiler. These options repeat that:

| Option | What it is for |
| --- | --- |
| `HOMM4_EXACT=ON` | Uses the original folder names, line numbers, build times and compilers and the tables of the link, and compares at the end. |
| `HOMM4_GAME_EXE` | Your `heroes4.exe`. |
| `HOMM4_EDITOR_EXE` | Your `campaign_editor.exe`. Without it the game is built alone, and without `HOMM4_GAME_EXE` the editor alone. |
| `HOMM4_EDITOR_HEADERS` | A folder that `tools/editor_headers.py` made, for a build without a network. |
| `HOMM4_FAKETIME_LIB` | [libfaketime](https://github.com/wolfcw/libfaketime), which shows the compiler and the linker the original date and time. The compiler makes up some names from the current time, and they decide where data ends up in the file. Most distributions have a package for it. |
| `HOMM4_MSVC_SP3_DIR` | Visual C++ 6.0 SP3, which compiled zlib: [`homm3-toolchain-vc6-sp3.tar.xz`](https://github.com/sushi-shi/homm3-decomp/releases/tag/toolchain-vc6-sp3). |
| `HOMM4_MSVC5_DIR` | Visual C++ 5.0, which compiled SmartHeap: `homm4-toolchain-vc5-rtm.tar.xz` from the [toolchain](https://github.com/sushi-shi/homm4-decomp/releases/tag/toolchain-vc6-sp5). |
| `HOMM4_MSVCRT` | `MSVCRT-6.00.8797.DLL` from the [toolchain](https://github.com/sushi-shi/homm4-decomp/releases/tag/toolchain-vc6-sp5). The linker runs on it, and it decides the order of the imports and of the linker's list of functions. |

```sh
cmake -S . -B build/exact -G Ninja -DHOMM4_EXACT=ON \
  -DHOMM4_MSVC_DIR=/path/to/homm4-toolchain-vc6-sp5/msvc \
  -DHOMM4_DIRECTX_DIR=/path/to/homm4-toolchain-directx-8.0/directx \
  -DHOMM4_MSVC_SP3_DIR=/path/to/homm3-toolchain-vc6-sp3/msvc \
  -DHOMM4_MSVC5_DIR=/path/to/homm4-toolchain-vc5-rtm/msvc \
  -DHOMM4_MSVCRT=/path/to/MSVCRT-6.00.8797.DLL \
  -DHOMM4_FAKETIME_LIB=/path/to/libfaketime.so.1 \
  -DHOMM4_GAME_EXE=/path/to/heroes4.exe
cmake --build build/exact
```

To compare another file with the original:

```sh
python3 tools/compare.py build/src/game/heroes4.exe /path/to/heroes4.exe
python3 tools/compare.py build/src/campaign_editor/campaign_editor.exe /path/to/campaign_editor.exe
```
