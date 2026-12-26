"""homm4.build.vendor - the libraries of other makers that the game was linked with.

    config/retail/imports/*.c, *.def   Bink and Miles: only the DLLs hold code
        --> build/link/binkw32.lib, mss32.lib       import libraries, written by LINK
    vendor/smartheap-6.01              SmartHeap, reconstructed
        --> build/link/haw32m.lib                   homm4.build.rebuilt: what is not exact is cut out of the executable
    config/retail/stand-ins.tsv        one object of Miles
        --> build/link/mss32.lib                    homm4.build.stand_ins: cut out of the executable, NOT RECONSTRUCTED

The libraries of DirectX 8.0 are the SDK's own.

GameSpy's library is another case. Of three files the program has only the data, which our C files hold. The functions are in
config/retail/gamespy.tsv, all of them dropped, and homm4.core.placeholders puts them behind the data:

    gamespy_query.c --CL--> gamespy_query.obj    | .data | .bss | .text dropped: cc cc cc ... | .text ... |

The makers of Bink and Miles got their import libraries from LINK, beside the DLL. So we link a DLL that has the same exports, with
empty functions, with the same LINK and at the same time:

    binkw32.c --CL--> binkw32.obj --LINK /DLL /LINK50COMPAT--+--> binkw32.lib
                                                             +--> binkw32.dll, which nobody uses

The library of Bink 1.0p proves it, which was published with the source of Jedi Outcast: a DLL with its 83 names gives that file, all
58,414 bytes. Each import is an object in the old form there, not only a name, and the Rich header of our executable counts such
objects, 22 of LINK 6.00.8447: 2 + 13 of Bink, 2 + 4 of Miles, and one more import of Miles that was dropped.
"""
from __future__ import annotations

import shutil
from collections import defaultdict
from pathlib import Path

from homm4.build import rebuilt, stand_ins
from homm4.build.stand_ins import Range
from homm4.core import tables, wine
from homm4.core.project import SPEC, directx, toolchain

IMPORTS = tables.RETAIL / "imports"
#: DLL -> the time when its maker linked it. LINK writes it into the library.
DLLS = {"binkw32.dll": 957406694, "mss32.dll": 1003272951}
GAMESPY = tables.RETAIL / "gamespy.tsv"


def import_library(dll: str, folder: Path) -> Path:
    """The library that LINK writes beside a DLL with the exports of the maker's."""
    stem, folder = dll.partition(".")[0], folder / "imports"
    folder.mkdir(parents=True, exist_ok=True)
    source, names, made = IMPORTS / f"{stem}.c", IMPORTS / f"{stem}.def", folder / f"{stem}.lib"
    wine.tool("cl.exe", ["/c", "/Zl", f"/Fo{stem}.obj", wine.windows(source)], folder / f"{stem}.obj")
    wine.tool("link.exe", ["/dll", "/noentry", "/link50compat", *([f"/def:{wine.windows(names)}"] if names.exists() else []),
                           f"/out:{dll}", f"/implib:{stem}.lib", f"{stem}.obj"], made, clock=DLLS[dll])
    return made


def originals() -> dict[str, list[Range]]:
    """Library -> what of it is cut out of the executable."""
    return {"mss32": stand_ins.ranges()["mss32"], "haw32m": [part for one in rebuilt.objects() for part in one.cut]}


def cut_out() -> dict[str, list[tuple[int, int]]]:
    """Section -> the ranges of the executable that ours has from there: nothing of them is recovered, no figure may count them."""
    found = defaultdict(list)
    for part in (part for parts in originals().values() for part in parts):
        if part.section not in (".bss", "common"):
            found[part.section].append((part.start, part.end))
    return found


def libraries(folder: Path) -> dict[str, int]:
    """Write every library into `folder`; name -> how many of its bytes are the original's own."""
    imports, own = {dll.partition(".")[0]: import_library(dll, folder) for dll in DLLS}, {}
    symbols = {short: name for library in imports.values() for short, name in stand_ins.imported(library).items()}
    for library, made in imports.items():
        shutil.copyfile(made, folder / f"{library}.lib")
    made = {"mss32": {f"mss32_{number}.obj": data for number, data in enumerate(stand_ins.stand_in("mss32", symbols), 1)},
            "haw32m": {one.file: one.data for one in rebuilt.objects()}}
    for library, parts in originals().items():
        own[library] = sum(part.end - part.start for part in parts if part.section not in (".bss", "common"))
        objects = made[library]
        for file, data in objects.items():
            (folder / file).write_bytes(data)
        both = [wine.windows(imports[library])] if library in imports else []
        wine.tool("lib.exe", [f"/out:{library}.lib", *both, *objects], folder / f"{library}.lib")
    return {library: own.get(library, 0) for library in (*imports, *own)}


def places() -> list[Path]:
    """Where the finished libraries stand: the SDK's folder in front of Visual C++'s, as its dxsetenv.bat sets it."""
    return [directx() / "lib", toolchain(SPEC["toolchain"]["default"]) / "lib"]


def folders() -> str:
    """LIB, as LINK reads it."""
    return ";".join(map(wine.windows, places()))


def command(names: tuple[str, ...], made: set[str]) -> list[str]:
    """The libraries on LINK's line: those that this module writes, and the others as their files are called."""
    found = {}
    for folder in reversed(places()):
        found |= {file.name.lower(): file.name for file in folder.iterdir()}
    return [f"{name}.lib" if name in made else found[f"{name}.lib"] for name in names]
