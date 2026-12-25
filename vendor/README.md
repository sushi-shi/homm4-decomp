# Vendor dependencies

`zlib-1.1.3/` is the part of the official zlib 1.1.3 release that the game was linked with: the files for deflate, inflate and
the checksums, without `gzio.c` and the examples. They are unchanged. `config/units.toml` compiles them as C with
Service Pack 3 and `/Gr`, which the executable proves. The official `zlib-1.1.3.tar.gz` has the SHA-256
`cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4`.

Nothing here may be reformatted, patched or annotated.

The other dependencies are not in the repository, because we have neither their sources nor the right to pass them on:

| Library | How the game uses it | What stands in for it here |
| --- | --- | --- |
| Miles Sound System, Bink | `Mss32.dll`, `binkw32.dll` | [include/mss.h](../include/mss.h), [include/bink.h](../include/bink.h): written from the import table, the calls and the public documentation |
| DirectPlay 8 | COM | [include/dplay8.h](../include/dplay8.h), written from the calls and the public documentation |
| DirectDraw, DirectSound, Windows | DLLs | the headers and import libraries of the toolchain |
| SmartHeap 6.01 | linked in | [include/smrtheap.h](../include/smrtheap.h) for the calls |
| The C and C++ runtime | linked in | the libraries of the toolchain |

For `homm4 link`, `config/retail/vendor-imports.tsv` and `config/retail/stand-ins.tsv` say what the missing libraries supply
and which ranges of the executable stand for them. Nothing of that counts as reconstructed.
