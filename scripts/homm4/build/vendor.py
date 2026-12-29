"""homm4.build.vendor - the libraries of other makers that the game was linked with.

    vendor/bink-1.0j/binkw32.c         Bink and Miles: only the DLLs hold code
    vendor/miles-6.1c/mss32.c, mss32.def
        --> build/link/binkw32.lib, mss32.lib       import libraries, written by LINK
    vendor/smartheap-6.01              SmartHeap, reconstructed
        --> build/link/haw32m.lib                   by LIB
    vendor/miles-6.1c/cleanup.c        the one object of Miles that is no import, reconstructed
        --> build/link/mss32.lib                    behind the imports

The libraries of DirectX 8.0 are the SDK's own.

An object may say which compiler made it, in the symbol @comp.id, and LINK counts these numbers in the program's Rich header. Miles'
one object came from the compiler of the Processor Pack. Ours writes the same code, so the object gets the maker's number and nothing
else of it changes:

    cleanup.c  --CL-->  mss_cleanup.obj   @comp.id 10/8966   | .text MSS_auto_cleanup | .text MSS_cleanup |
                        in mss32.lib      @comp.id 48/9044   | .text MSS_auto_cleanup | .text MSS_cleanup |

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
from pathlib import Path

from homm4.compile import cc
from homm4.core import coff, image, tables, wine
from homm4.core.project import ROOT, SPEC, directx, toolchain

#: Library -> what its DLL exports, as a source file and, where the names are plain, a list of them beside it.
EXPORTS = {"binkw32": ROOT / "vendor/bink-1.0j/binkw32.c", "mss32": ROOT / "vendor/miles-6.1c/mss32.c"}
#: DLL -> the time when its maker linked it. LINK writes it into the library.
DLLS = {"binkw32.dll": 957406694, "mss32.dll": 1003272951}
GAMESPY = tables.RETAIL / "gamespy.tsv"


def import_library(dll: str, folder: Path) -> Path:
    """The library that LINK writes beside a DLL with the exports of the maker's."""
    stem, folder = dll.partition(".")[0], folder / "imports"
    folder.mkdir(parents=True, exist_ok=True)
    source, names, made = EXPORTS[stem], EXPORTS[stem].with_suffix(".def"), folder / f"{stem}.lib"
    wine.tool("cl.exe", ["/c", "/Zl", f"/Fo{stem}.obj", wine.windows(source)], folder / f"{stem}.obj")
    wine.tool("link.exe", ["/dll", "/noentry", "/link50compat", *([f"/def:{wine.windows(names)}"] if names.exists() else []),
                           f"/out:{dll}", f"/implib:{stem}.lib", f"{stem}.obj"], made, clock=DLLS[dll])
    return made


def objects(library: str) -> dict[str, bytes]:
    """The objects of haw32m or mss32 that we compile, in the maker's order, with the signature of the maker's compiler."""
    found, compiler = {}, tables.signature(library)
    for unit in tables.library_units(library):
        path = cc.BASE / f"{unit}.obj"
        if not path.is_file():
            raise SystemExit(f"[link] {path} is missing: homm4 build --fast {unit}")
        object_ = coff.Coff.read(path)
        found[path.name] = object_.write() if coff.sign(object_, compiler) else path.read_bytes()
    return found


def libraries(folder: Path) -> list[str]:
    """Write every library into `folder`: their names."""
    imports = {dll.partition(".")[0]: import_library(dll, folder) for dll in DLLS}
    for library, made in imports.items():
        shutil.copyfile(made, folder / f"{library}.lib")
    for library in ("mss32", "haw32m"):
        compiled = objects(library)
        for file, data in compiled.items():
            (folder / file).write_bytes(data)
        both = [wine.windows(imports[library])] if library in imports else []
        wine.tool("lib.exe", [f"/out:{library}.lib", *both, *compiled], folder / f"{library}.lib")
    return [*imports, "haw32m"]


def places() -> list[Path]:
    """Where the finished libraries stand: the SDK's folder in front of Visual C++'s, as its dxsetenv.bat sets it."""
    tree = toolchain(SPEC["toolchain"]["default"])
    return [directx() / "lib", tree / "lib"] if image.IS_GAME else [tree / "lib", tree / "mfc/LIB"]


def folders() -> str:
    """LIB, as LINK reads it."""
    return ";".join(map(wine.windows, places()))


def command(names: tuple[str, ...], made: set[str]) -> list[str]:
    """The libraries on LINK's line: those that this module writes, and the others as their files are called."""
    found = {}
    for folder in reversed(places()):
        found |= {file.name.lower(): file.name for file in folder.iterdir()}
    return [f"{name}.lib" if name in made else found[f"{name}.lib"] for name in names]
