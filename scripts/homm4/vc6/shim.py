"""homm4.vc6.shim - a copy of a toolchain whose second pass tells what it does.

    the toolchain + tools/vc6/shim.c + places.tsv --> build/vc6/<compiler>/bin/   CL with the shim as C2.DLL
                                                      build/vc6/<compiler>/back/  the same without a first pass: it starts
                                                                                  from saved streams
    a unit --that CL--> build/vc6/units/<unit>/   ilin ilgl ilsy ilex   what the first pass handed over
                                                  trace.txt             the events of the inline pass
                                                  flow.txt              the events of the passes over jumps
                                                  registers.txt         those of registers and the frame
                                                  ranks.txt             the ranks of operands and their comparisons

The object of such a run is compared with that of the untouched compiler and thrown away.
"""
from __future__ import annotations

import hashlib
import shutil
from pathlib import Path

from homm4.compile import cc
from homm4.core import wine
from homm4.core.project import ROOT, SPEC, find_ci, sources, toolchain
from homm4.vc6 import places

SOURCE = ROOT / "tools/vc6/shim.c"
UNITS = places.OUT / "units"
STREAMS = ("ilin", "ilgl", "ilsy", "ilex")


def header(compiler: str) -> str:
    """places.h: PLACE_x is an address in C2.DLL, HOOK_x the first fields of a Hook."""
    lines = ["/* Made by homm4.vc6.shim from the table of places. */"]
    for (dll, name), found in places.places(compiler).items():
        if dll != "C2.DLL":
            continue
        lines.append(f"#define PLACE_{name} {found.rva:#x}")
        if found.kind == "hook" and not found.relative:
            data = [found.bytes[i:i + 2] for i in range(0, len(found.bytes), 2)]
            lines.append(f'#define HOOK_{name} "{name}", {found.rva:#x}, {len(data)}, '
                         f'"{"".join("\\x" + ("00" if byte == ".." else byte) for byte in data)}", '
                         f'"{"".join("\\0" if byte == ".." else "\\1" for byte in data)}"')
    return "\n".join(lines) + "\n"


def _key(compiler: str) -> str:
    return "".join(f"{hashlib.sha256(text).hexdigest()}\n" for text in
                   (SOURCE.read_bytes(), Path(__file__).read_bytes(), header(compiler).encode()))


def overlay(compiler: str) -> Path:
    """CL.EXE of the copied toolchain, made when it is missing or old."""
    folder = places.OUT / compiler / "bin"
    record, key = folder / "shim.key", _key(compiler)
    if record.is_file() and record.read_text() == key:
        return folder / "CL.EXE"
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    for path in (toolchain(compiler) / "bin").iterdir():
        if path.suffix.lower() == ".dll" or path.name.lower() == "cl.exe":
            shutil.copyfile(path, folder / ("C2_real.dll" if path.name.lower() == "c2.dll" else path.name.upper()))
    (folder / "places.h").write_text(header(compiler))
    shutil.copyfile(SOURCE, folder / "shim.c")
    wine.tool("cl.exe", ["/c", "/O1", "/W3", "/MT", "/Foshim.obj", "shim.c"], folder / "shim.obj")
    wine.tool("link.exe", ["/dll", "/out:C2.DLL", "/export:_InvokeCompilerPass@12", "/export:_AbortCompilerPass@4",
                           "shim.obj"], folder / "C2.DLL")
    back = folder.parent / "back"
    shutil.rmtree(back, ignore_errors=True)
    shutil.copytree(folder, back)
    for name in ("C1.DLL", "C1XX.DLL"):
        shutil.copyfile(folder / "C2.DLL", back / name)
    record.write_text(key)
    return folder / "CL.EXE"


def compile_with(unit: str, out: Path, **say: str) -> bytes:
    """The object of a unit from the copied toolchain; `say` goes to the shim."""
    out.parent.mkdir(parents=True, exist_ok=True)
    cl = overlay(sources()[unit].compiler)
    cc.compile_to(out, unit, cc.flags_of(unit), cl.parent.parent / "back" / cl.name if "VC6_FEED" in say else cl, **say)
    data = out.read_bytes()
    out.unlink()
    return data


def direct(unit: str) -> bytes:
    """The object of a unit from the untouched compiler."""
    cc.compile_unit(unit, debug=False)
    return (cc.BASE / f"{unit}.obj").read_bytes()


def wanted(unit: str) -> str:
    """The key of the unit's streams and traces as the sources stand: that of its object, and the shim."""
    return cc.wanted(unit, cc.flags_of(unit)) + _key(sources()[unit].compiler)


def capture(unit: str) -> Path:
    """The folder with the streams and the trace of a unit, brought up to date."""
    folder = UNITS / unit
    record = folder / "key"
    key = wanted(unit)
    if record.is_file() and record.read_text() == key:
        return folder
    record.unlink(missing_ok=True)
    data = compile_with(unit, folder / "traced.obj", VC6_SAVE="il", VC6_TRACE="trace.txt",
                        VC6_FLOW="flow.txt", VC6_REGISTERS="registers.txt", VC6_RANKS="ranks.txt")
    if data != direct(unit):
        raise SystemExit(f"[vc6] {unit}: the traced compiler makes another object")
    record.write_text(key)
    return folder
