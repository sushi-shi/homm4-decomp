# Integer types

[Source guide](README.md)

`long` has 32 bits on Windows and 64 bits on 64-bit Linux. The game's own
code therefore names its integers by size. The names come from
[fixed_ints.h](../include/game/fixed_ints.h) and work in Visual C++ 6.0 too.
Every source file of the game has them through `precompiled.h`, and every one
of the campaign editor through `stdafx.h`. A source of
the campaign editor has them through `stdafx.h`, or includes `fixed_ints.h`
itself when it reads neither: the maps, objects and scripts of the editor need
no MFC.

| Use | For |
| --- | --- |
| `i8` `i16` `i32` `i64` | signed numbers |
| `u8` `u16` `u32` `u64` | unsigned numbers and raw bytes |
| `intptr_t`, `uintptr_t` | a number that can also hold a pointer |
| `size_t` | a size in memory, or a position from `std::string::find` |
| `char` | text |
| `DWORD`, `LONG`, `WPARAM`, `LPARAM`, `DPNHANDLE` ... | values that Windows or DirectX defines |
| `uLongf` | sizes for zlib |
| `std::streamoff` | a distance in a stream |

Files and network messages use the fixed sizes only. `size_t` and
`intptr_t` change with the target and must not appear in them. Print `i32`
with `%d` and `u32` with `%u`.

The original types remain where another interface fixes them: functions with
a Windows calling convention, `vendor/`, `include/smrtheap.h` and
`include/htmlhelp.h`. MFC and Objective Toolkit, the bought library that the
campaign editor is linked with, name their own types (`UINT`, `BOOL`,
`LRESULT`), and they stay as well. An override of one of their functions that
returns `int` may say `i32`: that is the same type.

Bink's header defines macros named `u8`, `u16` and `u32`. `fixed_ints.h`
removes them, so include it after that header.

`int` and `long` are the same type now, and so are their unsigned forms. Two
functions or two specialisations of a template that differed only in that
are one. The stream operators `<<` and `>>` of
[streambuf_operators.h](../include/game/streambuf_operators.h) write a number
with the size of its type, so a value keeps its size in a file or a message
as long as its type keeps its name.

## Converting code

[tools/fixed_ints.py](../tools/fixed_ints.py) changes the original types to
these names. It leaves comments, strings and preprocessor lines alone.
Running it again changes nothing.

```sh
python3 -I tools/fixed_ints.py check
python3 -I tools/fixed_ints.py convert
python3 -I tools/fixed_ints.py convert src/game/town.cpp
```

`check` lists the files that still have original types. The script adds the
include to headers only. Three things also need a person: `%ld` and `%lu`
formats, a `long*` that goes to a Windows, DirectX, zlib or C library
function, and an expression that needs a `long`, such as a distance that is
added to a stream position. The compiler finds all three.

## Merging a branch that has the original types

`source-complete-3.0` keeps the original types. In an ordinary merge every
incoming line with such a type conflicts or brings the old type back.
`merge` first makes converted copies of the common ancestor and of the
incoming branch. It merges those, so only the real changes are left:

```sh
python3 -I tools/fixed_ints.py merge source-complete-3.0
```

`homm4 ripple merge engine` on `decomp-complete-3.0` calls it and commits the
result. Called by hand, it leaves the merge uncommitted: resolve what conflicts,
build, then run `git commit`. The commit has both branches as parents, as usual. A small
merge may pass without a conflict and still bring in original types. `check`
finds them.

A branch that receives this conversion for the first time needs one step
before its merge. Take the header and the script, convert, and commit:

```sh
git checkout engine-complete-3.0 -- include/game/fixed_ints.h tools/fixed_ints.py
python3 -I tools/fixed_ints.py convert
git commit -am "Name the integer types by size"
python3 -I tools/fixed_ints.py merge engine-complete-3.0
```

Files that only that branch has may stay as they are. Give `convert` the
folders to change in that case.

## What a 64-bit build still needs

[engine_types.cpp](../tests/engine_types.cpp) checks the structures that go
to a file or to another player as one block of bytes, and the sizes of the
names above. It is right for a 32-bit program:

- The sizes of `std::string`, `std::vector` and the other classes of the
  standard library are those of Visual C++ 6.0. Another library has others,
  and with it every class of the game that holds one.
- A pointer to a member function has 8 or 12 bytes.
- Bink, the Miles Sound System and SmartHeap take pointers as 32-bit
  numbers. The libraries exist for 32-bit Windows only.
- Counts from `size()` and `strlen` go into `i32`. The values are small, so
  this is safe.
