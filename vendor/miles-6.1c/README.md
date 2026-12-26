# Miles Sound System 6.1c

The game ships `Mss32.dll` 6.1c, linked on 16 October 2001. No public copy of the header of 6.1c is known. `orig/Mss.h` is the
closest one: 6.1a of 6 March 2001, unmodified.

`include/Mss.h` is the copy that the game is compiled with. `Mss.h.patch` is its difference from `orig/`, only what the DLL
proves: the version. `MSS_VERSION_DATE` and `MSS_SUB_VERSION` are still those of 6.1a, since nothing shows what 6.1c says.

By the vendor's own list of changes, 6.1b (6 September 2001) repairs the Mac version, and 6.1c (15 October 2001) adds
`AIL_set_3D_rolloff_factor`, `AIL_set_3D_doppler_factor` and `AIL_set_3D_distance_factor`, an override for the allocation of
memory and a count of references for the modules. The DLL exports the three functions and three more that read the same values.
The header does not declare them, because their types are not proven here, and the game does not import them.

What the game uses is the same in both versions: it imports `AIL_startup`, `AIL_shutdown`, `RIB_find_files_provider` and
`RIB_request_interface`, all four with the decorated names of the header, and their places in the game's import table are those
in the DLL 6.1c. The macros `FN`, `PR` and `RIB_request` give the tables and calls of `src/game/mp3_stream.cpp`, and
`AIL_startup` the call of `MSS_auto_cleanup`, which the program contains. Check any other declaration against the DLL before you
rely on it.

## The function in the program

`cleanup.c` is ours: the one object of Miles that is no import. The maker's `mss32.lib` holds it beside the imports, and the macro
`AIL_startup` calls it, so that the program shuts Miles down when it ends. It is reconstructed from the program's 32 bytes at
`0x008d9860`, and both functions are exact.

The program's Rich header counts one object of the C compiler with the number 48/9044, the one of the Processor Pack for Visual C++ 6.0.
No other object is left for it. The compiler of Service Pack 5, which the project uses, writes the same code. So the file is compiled
with that one, and `homm4 link` writes the maker's number into the copy of the object that goes into `mss32.lib`
(`scripts/homm4/build/rebuilt.py`). The number changes nothing but the header of the program.

It calls `AIL_shutdown` through the library's thunk and not through the import table, so the maker did not declare it there as `Mss.h`
does, with `__declspec(dllimport)`.

## The header's origin

Where the copy was published: in the repository of a private project that rebuilds another game. That it is the vendor's text
follows from the published source of Jagged Alliance 2, which has the same version: the two differ only in changes that the
authors of Jagged Alliance 2 marked as theirs.

Terms: the header has a copyright line of RAD Game Tools, Inc. and states no terms, so nothing here grants any. CC0, the
licence of this project, does not cover this file.

| File | SHA-256 |
| --- | --- |
| `orig/Mss.h` | `1ecca3dccc7ef87e96e1a92ba103284c0e386a0c61d8b4365e9ae0f1327c1086` |
| `include/Mss.h` | `9b57b16624fb6faf8d029b28bdccccb8c36246c49daeeeabaaf68238880408df` |
| `Mss32.dll` of the game, 6.1c | `2a515199cc7a2e1ccd8d756efdaab07cedd5c3052309ef1c7499c2560e2097bd` |
