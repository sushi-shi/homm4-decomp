"""homm4.vc6.shim - a copy of a toolchain whose second pass tells what it does.

    the toolchain + tools/vc6/shim.c + places.tsv --> build/vc6/<compiler>/bin/   CL with the shim as C2.DLL
                                                      build/vc6/<compiler>/back/  the same without a first pass: it starts
                                                                                  from saved streams
    a unit --that CL--> build/vc6/units/<unit>/   ilin ilgl ilsy ilex   what the first pass handed over
                                                  trace.txt             the events of the inline pass
                                                  flow.txt              the events of the passes over jumps
                                                  registers.txt         those of registers and the frame
                                                  ranks.txt             the ranks of operands and their comparisons

A unit of config/exact/names-in-front.tsv has such a copy of its own, made from the compiler that counts the names more.

The object of such a run is compared with that of the untouched compiler and thrown away.
"""
from __future__ import annotations

import hashlib
import shutil
from pathlib import Path

from homm4.compile import cc
from homm4.core import wine
from homm4.core.project import ROOT, sources
from homm4.vc6 import places

SOURCES = ROOT / "tools/vc6"
UNITS = places.OUT / "units"
STREAMS = ("ilin", "ilgl", "ilsy", "ilex")


def hook(name: str, rva: int, pattern: str) -> str:
    """The first fields of a Hook in C; `pattern` as in places.tsv."""
    data = [pattern[i:i + 2] for i in range(0, len(pattern), 2)]
    return (f'"{name}", {rva:#x}, {len(data)}, "{"".join("\\x" + ("00" if byte == ".." else byte) for byte in data)}", '
            f'"{"".join("\\0" if byte == ".." else "\\1" for byte in data)}"')


def header(compiler: str, dll: str) -> str:
    """places.h: PLACE_x is an address in the DLL, HOOK_x the first fields of a Hook."""
    lines = ["/* Made by homm4.vc6.shim from the table of places. */"]
    for (owner, name), found in places.places(compiler).items():
        if owner == dll:
            lines.append(f"#define PLACE_{name} {found.rva:#x}")
            if found.kind == "hook" and not found.relative:
                lines.append(f"#define HOOK_{name} {hook(name, found.rva, found.bytes)}")
    return "\n".join(lines) + "\n"


def texts(compiler: str, source: str, dll: str, **more: str) -> dict[str, str]:
    """What the DLL is compiled from: a source of tools/vc6 and its headers, by the names that it includes them under."""
    return {"shim.c": (SOURCES / source).read_text(), "hook.h": (SOURCES / "hook.h").read_text(),
            "places.h": header(compiler, dll)} | {f"{name}.h": text for name, text in more.items()}


def key(made_from: dict[str, str]) -> str:
    return "".join(f"{hashlib.sha256(text.encode()).hexdigest()}\n" for text in (*made_from.values(), Path(__file__).read_text()))


def folder_of(compiler: str, more: int, name: str) -> Path:
    """Where a copied toolchain lies: `more` as in cc.program."""
    return places.OUT / compiler / (f"{name}-{more}" if more else name)


def make(folder: Path, compiler: str, dll: str, made_from: dict[str, str], more: int = 0) -> bool:
    """Copy the toolchain into the folder, with the compiled texts in the place of a DLL and the real one beside it. False: that is
    there already."""
    record = folder / "shim.key"
    if record.is_file() and record.read_text() == key(made_from):
        return False
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    for path in cc.program(compiler, more).parent.iterdir():
        if path.suffix.lower() == ".dll" or path.name.lower() == "cl.exe":
            real = path.name.lower() == dll.lower()
            shutil.copyfile(path, folder / (f"{Path(dll).stem}_real.dll" if real else path.name.upper()))
    for name, text in made_from.items():
        (folder / name).write_text(text)
    wine.tool("cl.exe", ["/c", "/O1", "/W3", "/MT", "/Foshim.obj", "shim.c"], folder / "shim.obj")
    wine.tool("link.exe", ["/dll", f"/out:{dll}", "/export:_InvokeCompilerPass@12", "/export:_AbortCompilerPass@4", "shim.obj"],
              folder / dll)
    record.write_text(key(made_from))
    return True


def overlay(compiler: str, more: int = 0) -> tuple[Path, Path]:
    """CL.EXE of the copied toolchain, made when it is missing or old, and that of the copy without a first pass."""
    folder, back, half = (folder_of(compiler, more, name) for name in ("bin", "back", "back.new"))
    if make(folder, compiler, "C2.DLL", texts(compiler, "shim.c", "C2.DLL"), more) or not back.is_dir():
        for old in (back, half):
            shutil.rmtree(old, ignore_errors=True)
        shutil.copytree(folder, half)
        for name in ("C1.DLL", "C1XX.DLL"):
            shutil.copyfile(folder / "C2.DLL", half / name)
        half.rename(back)
    return folder / "CL.EXE", back / "CL.EXE"


def compile_with(unit: str, out: Path, **say: str) -> bytes:
    """The object of a unit from the copied toolchain; `say` goes to the shim."""
    out.parent.mkdir(parents=True, exist_ok=True)
    whole, second = overlay(sources()[unit].compiler, cc.names_more(unit))
    cc.compile_to(out, unit, cc.flags_of(unit), second if "VC6_FEED" in say else whole, **say)
    data = out.read_bytes()
    out.unlink()
    return data


def direct(unit: str) -> bytes:
    """The object of a unit from the untouched compiler."""
    cc.compile_unit(unit, debug=False)
    return (cc.BASE / f"{unit}.obj").read_bytes()


def wanted(unit: str) -> str:
    """The key of the unit's streams and traces as the sources stand: that of its object, and the shim."""
    return cc.wanted(unit) + key(texts(sources()[unit].compiler, "shim.c", "C2.DLL"))


def capture(unit: str) -> Path:
    """The folder with the streams and the trace of a unit, brought up to date."""
    folder = UNITS / unit
    record, now = folder / "key", wanted(unit)
    if record.is_file() and record.read_text() == now:
        return folder
    record.unlink(missing_ok=True)
    data = compile_with(unit, folder / "traced.obj", VC6_SAVE="il", VC6_TRACE="trace.txt",
                        VC6_FLOW="flow.txt", VC6_REGISTERS="registers.txt", VC6_RANKS="ranks.txt")
    if data != direct(unit):
        raise SystemExit(f"[vc6] {unit}: the traced compiler makes another object")
    record.write_text(now)
    return folder
