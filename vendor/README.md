# Vendor dependencies

`zlib-1.1.3/` is the part of the official zlib 1.1.3 release that the game was linked with: the files for deflate, inflate and
the checksums, without `gzio.c` and the examples. They are unchanged. `config/units.toml` compiles them as C with
Service Pack 3 and `/Gr`, which the executable proves. The official `zlib-1.1.3.tar.gz` has the SHA-256
`cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4`.

Bink and the Miles Sound System came with the game as DLLs. The folder has the version that the game used, and holds:

- `orig/`: the closest public headers of the vendor, unmodified;
- `include/`: the copy that the game is compiled with;
- `*.patch`: the difference between the two, only what is proven for the version of the game; and
- `README.md`: the versions, how they were proven, where the copy was published and under which terms.

| Library | Version of the game | Headers | Used by |
| --- | --- | --- | --- |
| [Bink](bink-1.0j/README.md) | 1.0j | 1.0p | `src/game/bink_wrapper.cpp` |
| [Miles Sound System](miles-6.1c/README.md) | 6.1c | 6.1a | `src/game/mp3_stream.cpp` |

A patch is no claim that the headers are those of the version of the game. A declaration that it leaves alone may belong to the
later or earlier version: check it against the DLL before you rely on it, and add what you prove as a hunk of its own.

Nothing here may be reformatted or annotated. Files keep the names, the line ends and the terms of their vendors. The licence of
this project, CC0, covers only what is ours, so not these files.

## Not in this folder

| Library | How the game uses it | What stands in for it here |
| --- | --- | --- |
| DirectPlay, DirectDraw, DirectSound | COM and DLLs | the DirectX 8.0 SDK, a part of the toolchain ([config/project.toml](../config/project.toml), `[toolchain.directx]`) |
| GameSpy, query and reporting | linked in, all functions dropped | its terms forbid a copy; the 468 bytes of data are written from the program: `src/game/gamespy_*.c` |
| Windows | DLLs | the headers and import libraries of the toolchain |
| SmartHeap 6.01 | linked in | [include/smrtheap.h](../include/smrtheap.h), our own declarations of what the game calls |
| The C and C++ runtime | linked in | the libraries of the toolchain |

SmartHeap's headers say that they may not be redistributed without the written permission of the owner, so there is no copy of
them here. The closest version that was published is 5.0; our declarations were checked against it.

For `homm4 link`, `config/retail/vendor-imports.tsv` and `config/retail/stand-ins.tsv` say what the missing libraries supply
and which ranges of the executable stand for them. Nothing of that counts as reconstructed.
