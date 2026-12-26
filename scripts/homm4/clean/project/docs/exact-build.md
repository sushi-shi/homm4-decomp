# Building the closest version to the original

[Source guide](README.md)

You do not need this to build or play the game. It is for checking how
complete and correct the source is. The result is not the original
`heroes4.exe` yet. It will be, byte for byte, when the decompilation is
finished. It works on Linux only.

## With Nix

```sh
nix run .#exact -- /path/to/heroes4.exe
```

The path is your English GOG executable. A part of the original's code is not
free, so the build takes it from there. The command writes to
`build/exact/src/game`:

- `heroes4.exe`, the closest version, and `heroes4.map`, which says where
  each function and variable is. The same source gives the same file each
  time.
- `heroes4-gog.exe`, the same file with [the changes](#changes-after-the-link)
  that GOG's file has. It is written only when all of them have their place,
  so not yet.

Then it says how many bytes of each section are identical to the original.
It compares the bytes at the same place in both files. So where the linker kept
another function than in the original, nearly all bytes behind it count as
different, although the code there is the same.

## What is missing

Every function compiles to the machine code of the original. What still
differs is the finished file. The
[state of the work](https://github.com/sushi-shi/homm4-decomp/tree/decomp-complete-3.0#match-status)
says how much.

- **The linker's choice among equal functions.** Of functions with equal code
  the linker keeps only one. Which one depends on the sizes of all functions,
  also of those that nothing calls and that it drops. These left no code in the
  original, and we do not have the right list of them yet. So the linker often
  keeps another copy than in the original, and what comes behind it stands at
  another address.
- **Two blocks of ours** stand under `if (false)` in `t_adventure_ai::do_turn`.
  They make no code, but without them the compiler writes other code for the
  function. What the original had there is not known.
- **A few includes of ours.** Some files in [src/game](../src/game) read a
  header that they do not need. Its names move what the compiler keeps in
  memory, and there a byte of the type information or the code of a function
  depends on it. Which names the original had in front is not known.
- **SmartHeap 6.01**, the original's memory manager, and one function of the
  Miles Sound System. Neither is free. The exact build cuts them out of your
  executable, and [cmake/stand-ins](../cmake/stand-ins) says where they are.
  These bytes prove nothing, so they count as different. The linker dropped
  those functions of SmartHeap that nothing calls. They stand in the objects
  without code, because their sizes have a part in which functions the linker
  merges.
  The usual build has two small files in [src/libraries](../src/libraries).
- **A few C files.** The original was linked with the network library of
  GameSpy, but never calls it, so only some data of it is left. The files
  `gamespy_*.c` in [src/game](../src/game) have that data. The lost functions
  still count while the linker works: it loads what they name, and it chooses
  among equal functions from a list in which they stand. So the exact build
  puts them into three of these files without code, by
  [a table](../cmake/stand-ins/gamespy.tsv) of names and lengths. Which other
  files of the library there were is not known. `gamespy_rest_1.c` stands for
  them and only names what they called. Only the exact build has these files.

## Changes after the link

The file that GOG sells is not what the linker wrote. The copy protection of
the discs changed it first and then GOG did. The comparison undoes this, with
[a list of all changes](../cmake/post-link-edits.tsv):

| Kind | What was changed |
| --- | --- |
| `gog` | When the resolution changes, the game first tells its main window the new size, as if Windows had sent `WM_SIZE`. The header has a checksum, and a setting that keeps the game on the first processor. The resources were written again, with a manifest. |
| `disc` | SafeDisc left a copy of `strlen`, its name and version, and import tables without hints. |
| `decoy` | 260 calls behind the ends of functions, also by SafeDisc. Nothing reaches them. |

The source has none of these changes.

## Without Nix

Set up [the normal build](../README.md#build-without-nix) first. The compiler
and the linker put times and folder names into the program, and the original
build used two versions of the compiler. These options repeat that:

| Option | What it is for |
| --- | --- |
| `HOMM4_EXACT=ON` | Uses the original folder names, line numbers and build times, and the parts out of your executable. |
| `HOMM4_GAME_EXE` | Your executable. |
| `HOMM4_FAKETIME_LIB` | [libfaketime](https://github.com/wolfcw/libfaketime), which shows the compiler and the linker the original date and time. The compiler makes up some names from the current time, and they decide where data ends up in the file. Most distributions have a package for it. |
| `HOMM4_MSVC_SP3_DIR` | Visual C++ 6.0 SP3, which compiled zlib: [`homm3-toolchain-vc6-sp3.tar.xz`](https://github.com/sushi-shi/homm3-decomp/releases/tag/toolchain-vc6-sp3). |
| `HOMM4_MSVCRT` | `MSVCRT-6.00.8797.DLL` from the [toolchain](https://github.com/sushi-shi/homm4-decomp/releases/tag/toolchain-vc6-sp5). The linker runs on it, and it decides the order of the imports. |

```sh
cmake -S . -B build/exact -G Ninja -DHOMM4_EXACT=ON \
  -DHOMM4_MSVC_DIR=/path/to/homm4-toolchain-vc6-sp5/msvc \
  -DHOMM4_DIRECTX_DIR=/path/to/homm4-toolchain-directx-8.0/directx \
  -DHOMM4_MSVC_SP3_DIR=/path/to/homm3-toolchain-vc6-sp3/msvc \
  -DHOMM4_MSVCRT=/path/to/MSVCRT-6.00.8797.DLL \
  -DHOMM4_FAKETIME_LIB=/path/to/libfaketime.so.1 \
  -DHOMM4_GAME_EXE=/path/to/heroes4.exe
cmake --build build/exact
python3 tools/compare.py build/exact/src/game/heroes4.exe /path/to/heroes4.exe
```
