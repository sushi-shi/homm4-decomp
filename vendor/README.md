# Vendor dependencies

`zlib-1.1.3/` is the official zlib 1.1.3 release, all 103 files. The game was linked with 13 of them, those for deflate, inflate
and the checksums; `gzio.c`, the examples and `contrib/` are not in it. `config/units.toml` compiles the 13 as C with Service
Pack 3 and `/Gr`, which the executable proves. The official `zlib-1.1.3.tar.gz` has the SHA-256
`cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4`, and every file but `zconf.h` is the same as there.

One line of `zconf.h` is changed: it says that `ZEXPORT` is `__fastcall`. The library has that convention from `/Gr`, the game is
compiled without `/Gr`, and it calls `@inflate@8`, so its declarations must say so. That the authors wrote it in this header is
not proven. `orig/zconf.h` is the file of the release, and `zconf.h.patch` the difference.

`smartheap-6.01/` is the part of SmartHeap that the game contains, **reconstructed** from the program: C files of ours that Visual
C++ 5.0 compiles to the same bytes, all 141 functions. Nothing of the vendor is in it. [Its README](smartheap-6.01/README.md) says
what is proven and what is chosen.

The campaign editor also uses 11 of the zlib objects and its own build of SmartHeap with MFC support.
`htmlhelp/htmlhelp.cpp` is our reconstruction of the two functions from HTML Help Workshop used by the editor.
See [the editor's libraries](../docs/reference/editor-libraries.md).

`objective-toolkit/` is for the Stingray Objective Toolkit Pro 7.0, which the campaign editor is linked with (the `SEC*` classes). Its
[headers](../docs/reference/editor-libraries.md#the-toolkits-headers) are not ours to publish and are not here: `homm4 --image editor
init` fetches them. The folder holds `resources/`: the toolkit's own dialogs,
menus, toolbars and strings as `campaign_editor.exe` has them, **reconstructed** from the program as resource scripts that RC
compiles to the same bytes. Nothing of the vendor is in it; its pictures come from the player's own file, as the editor's do.

Bink and the Miles Sound System came with the game as DLLs. The folder has the version that the game used, and holds:

- `orig/`: the closest public headers of the vendor, unmodified;
- `include/`: the copy that the game is compiled with;
- `*.patch`: the difference between the two, only what is proven for the version of the game;
- `binkw32.c`, `mss32.c` and `mss32.def`: ours, the exports of the DLL as empty functions; and
- `README.md`: the versions, how they were proven, where the copy was published and under which terms.

| Library | Version of the game | Headers | Used by |
| --- | --- | --- | --- |
| [Bink](bink-1.0j/README.md) | 1.0j | 1.0p | `src/game/bink_wrapper.cpp` |
| [Miles Sound System](miles-6.1c/README.md) | 6.1c | 6.1a | `src/game/mp3_stream.cpp` |

A patch is no claim that the headers are those of the version of the game. A declaration that it leaves alone may belong to the
later or earlier version: check it against the DLL before you rely on it, and add what you prove as a hunk of its own.

Nothing of these three may be reformatted or annotated. Files keep the names, the line ends and the terms of their vendors. The
licence of this project, CC0, covers only what is ours, so not these files. `smartheap-6.01/` is ours.

## Not in this folder

| Library | How the game uses it | What stands in for it here |
| --- | --- | --- |
| DirectPlay, DirectDraw, DirectSound | COM and DLLs | the DirectX 8.0 SDK, a part of the toolchain ([config/project.toml](../config/project.toml), `[toolchain.directx]`) |
| GameSpy, query and reporting | linked in, but never called: only its data is left | its terms forbid a copy; the 468 bytes of data are written from the program: `src/game/gamespy_*.c`. What it has in .bss stands in [config/retail/gaps.tsv](../config/retail/gaps.tsv) |
| Windows | DLLs | the headers and import libraries of the toolchain |
| SmartHeap 6.01, the vendor's own files | linked in | [smartheap-6.01](smartheap-6.01/README.md), and [include/smrtheap.h](../include/smrtheap.h), our own declarations of what the game calls |
| The C and C++ runtime | linked in | the libraries of the toolchain |

The program names the version of SmartHeap itself, in the text `SmartHeap601MutexMovShrName`. SmartHeap's headers say that
they may not be redistributed without the written permission of the owner, so there is no copy of them here. The closest
version that was published is 5.0; our declarations were checked against it.

GameSpy's library was compiled in the game's project, as C. The text of `gqueryreporting.c` whose last change is of 9 November
2000 declares what the program has at `0x00a87938`, in the same order: nine names of queries, a record of 240 bytes that
begins with two invalid sockets, the pointer to it, and `master.gamespy.com` in 64 bytes. The next text that we know, with
changes up to 6 May 2002, has a record of 260 bytes, so the game had an older one. Behind it stand the padding table of
`md5c.c` and the 1 that the random numbers of `nonport.c` start with; `nonport.c` also calls `clock()`. That is read in the
sources and not compiled.

Nothing of it is here. The files have a copyright line of GameSpy Industries and no terms. The copy with the older text came
with the source release of Aliens versus Predator 2 by Monolith Productions (July 2002), whose agreement forbids passing it
on.

Of Miles' import library the program has one object with code, `miles-6.1c/cleanup.c`, reconstructed.

The import libraries of Bink and Miles are not here either. `homm4 link` makes them as their maker did: LINK 6.00.8447 writes one
beside a DLL. `bink-1.0j/binkw32.c` and `miles-6.1c/mss32.c` are such a DLL, with the vendor's exports and empty functions. The same was done
for Bink 1.0p, whose own library came with the source of Jedi Outcast, and the result is that library, byte for byte.
