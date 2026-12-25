# The Visual C++ 6 workspace and project file

`src/heroes4.dsw` and `src/game/heroes4.dsp` show the game as a project of Developer Studio 6: its sources, and the options of
the compiler and of the linker. Both files are **ours**. No byte of the original ones survives. `homm4 projects` makes them
from the tables that our own build reads, so nobody edits them.

```sh
homm4 projects            # whether the files say what the build does
homm4 projects --write    # write them, after a change of units.toml, of the includes or of the libraries
```

| Part | Read from |
| --- | --- |
| sources and the flags of each, include directories | `config/units.toml` |
| order of the sources | `config/retail/link-order.tsv` |
| libraries and options of the linker | `scripts/homm4/build/link.py` for the release, `debug_link.py` for the debug build |
| headers | the `#include` lines of the sources |

## What is evidence

- **The folder `game`**, and all sources in it: the names of the unnamed namespaces have the path, `C:\Work\game\army_mover.cpp`.
- **The order of the sources.** The IDE hands the objects to the linker in the order of the project, and the executable has
  them so: by name. The few that stand elsewhere, such as `combat_escape_data` between `popup_window` and `precompiled`, have a
  name of ours, and the original one began with other letters: `config/retail/unit-names.tsv`.
- **The flags of the release**, each from the code: [matching](../matching/README.md). One source has `/Ob1`, two do without the
  precompiled header, and `precompiled.cpp` makes it.
- **The debug configuration.** The linker map of October 2002 is that of a program `heroes4_debug`, with the symbols of `/GZ` and
  LIBCMTD, `/debug`, `/incremental:no` and `/mapinfo:fixups`.
- **The order of the libraries**, which is another one in each of the two links. `link.py` tells how it follows from the
  executable, `debug_link.py` from the map.

## What is convention

- The names of the project and of the workspace, and the folder of the workspace.
- The names of the configurations, `Win32 Release` and `Win32 Debug`, and their folders: those of a new project.
- The three groups of files, and the headers in the second one.
- The include directories. The original had its headers beside the sources; ours have a folder of their own.
- `/libpath`: `homm4 link` puts the libraries there that Visual C++ does not have.

## What is missing

- zlib is no project here but a library, as in the original link: another version of the compiler made it, and both builds took
  the same objects. SmartHeap, Bink and Miles were libraries, too.
- The nine C files, of which the linker keeps only data: two that name SmartHeap, and seven placeholders for GameSpy's library
  ([linked-objects.md](linked-objects.md)). `homm4 link` compiles them.
- `heroes4.ico` and the cursors of `heroes4.rc`. `homm4 link` takes them out of your executable.

The files have been compared with the tables, source by source and flag by flag. They have not been opened in Developer Studio
yet. For the exact program use `homm4 build` and `homm4 link`.
