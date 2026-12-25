# Bink 1.0j

The game ships `binkw32.dll` 1.0j, linked on 4 May 2000. No public copy of the headers of 1.0j is known. `orig/bink.h` and
`orig/rad.h` are the closest ones: 1.0p of 26 June 2000, unmodified.

`include/` is the copy that the game is compiled with. `bink.h.patch` and `rad.h.patch` are its differences from `orig/`, only
what the DLL proves:

- the version;
- `BinkSetIO`, `BinkOpenWaveOut` with its macro `BinkSoundUseWaveOut`, and `RADSetMemory` are not there: the DLL does not
  export them, while the import library of 1.0p has them.

`BINKDATE` is still that of 1.0p, since nothing shows what 1.0j says.

That the game was built with 1.0j, and not only shipped with it: its import table holds the place of each function among the
exports of the library it was linked with. All 13 are those of the DLL 1.0j. For `BinkPause`, `BinkWait`, `BinkSetVolume`,
`BinkSetSoundTrack` and `BinkSetSoundSystem` 1.0p has other places.

What the game uses is the same in both versions. All 13 functions that it imports have the same decorated name (so the same
size of the arguments) in the header, in the DLL and in the game. The members of `BINK` that it reads (`Width`, `Height`,
`Frames`, `FrameNum`, `FrameRects`, `NumRects`) and those of `BINKSUMMARY` (`TotalFrames`, `FrameRate`) are where the game
expects them, and the game reserves 124 bytes for a `BINKSUMMARY`, the size in the header. Check any other member or function
against the DLL before you rely on it.

Where the copy was published: in the source release of Star Wars Jedi Knight II: Jedi Outcast by Raven Software and Activision
(2013), which is under the GPL, version 2. A mirror of the SDK has the same two files.

Terms: `rad.h` has a copyright line of RAD Game Tools, Inc. Neither file states terms, so nothing here grants any. CC0, the
licence of this project, does not cover these files.

| File | SHA-256 |
| --- | --- |
| `orig/bink.h` | `25c9a43ae85386cd0d9e00fe5d1f3670814c7a6be2e7c5d8e9952a5fa8674f99` |
| `orig/rad.h` | `528d9fea30775f34af20c8779b44435e1d7e3ad1ad6c24e879aa81ac40719b69` |
| `include/bink.h` | `f55478708f602ed39caeac06354183dee5bf413e85600203a48135aa527ab484` |
| `include/rad.h` | `f80e7e884ae9f9110cc76bed9d07bec56ee6cdb177af27ae58ed2df7e691e722` |
| `binkw32.dll` of the game, 1.0j | `545f402be018bc905c03305322072e194d77b1a5ec20b62c34cdbc4c81c961fa` |
