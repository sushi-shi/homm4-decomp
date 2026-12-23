"""homm4.delink.synth_pdb - the PDB that vostok-delinker reads, made from the tracked tables.

One module for each unit, with one procedure for each function. Every address
that a relocation names gets a symbol of its own, and the name is the address:

    fn_401450      a function               stub_8fe5a0   an exception stub
    data_a4c100    .rdata or .data          iat_970100    an import slot

A place inside a function (a switch table, a catch block) is that function plus an addend.

The recipe is homm3's: YAML, `llvm-pdbutil yaml2pdb`, and one patched stream number.
"""
from __future__ import annotations

import re
import struct
import subprocess
from collections import defaultdict
from pathlib import Path

from homm4.census.eh import STUB, Band
from homm4.core import tables
from homm4.core.pe import Pe

ENGINE = "c:\\proj\\"
HEAD = """\
MSF:
  SuperBlock:
    BlockSize:       4096
    FreeBlockMap:    2
    NumBlocks:       0
    NumDirectoryBytes: 0
    Unknown1:        0
    BlockMapAddr:    0
PdbStream:
  Age:             1
  Guid:            '{00000000-0000-0000-0000-000000000000}'
  Signature:       0
  Features:        [ VC140 ]
  Version:         VC70
DbiStream:
  VerHeader:       V70
  Age:             1
  BuildNumber:     0
  PdbDllVersion:   0
  PdbDllRbld:      0
  Flags:           0
  MachineType:     x86
  Modules:"""


def symbols(image: Pe, band: Band) -> dict[int, str]:
    """RVA -> address name of everything that code refers to, functions included."""
    base = image.base
    names = {function.rva: f"fn_{base + function.rva:x}" for function in tables.functions()}
    names |= {rva: f"stub_{base + rva:x}" for rva in band.stubs}
    imports, size = image.directories[12]
    for site in tables.relocs():
        rva = image.dword(site) - base
        if not image.in_text(rva):
            names[rva] = f"{'iat' if imports <= rva < imports + size else 'data'}_{base + rva:x}"
    return names


def place(image: Pe, rva: int) -> tuple[int, int]:
    """(section number, offset)"""
    for number, section in enumerate(image.sections, 1):
        if section.rva <= rva < section.end:
            return number, rva - section.rva
    raise SystemExit(f"[delink] {rva:#x} is a relocation target outside every section")


def module(unit: str, functions: list[tuple[int, int, int, str]], data: list[tuple[int, int, str]]) -> list[str]:
    source = f"'{ENGINE}{unit}.c'"
    out = [f"    - Module:          '{ENGINE}{unit}'", f"      ObjFile:         '{ENGINE}{unit}'",
           "      SourceFiles:", f"        - {source}", "      Subsections:", "        - !FileChecksums",
           "          Checksums:", f"            - FileName:        {source}", "              Kind:            MD5",
           f"              Checksum:        {0:032X}"]
    for section, offset, size, _ in functions:
        out += ["        - !Lines", f"          CodeSize:        {size}", "          Flags:           [  ]",
                f"          RelocOffset:     {offset}", f"          RelocSegment:    {section}",
                "          Blocks:", f"            - FileName:        {source}", "              Lines:",
                "                - Offset:          0", "                  LineStart:       1",
                "                  EndDelta:        0", "                  IsStatement:     true",
                "              Columns:         []"]
    out += ["      Modi:", "        Records:"]
    for section, offset, size, name in functions:
        out += ["          - Kind:            S_GPROC32", "            ProcSym:", f"              CodeSize:        {size}",
                "              DbgStart:        0", "              DbgEnd:          0", "              FunctionType:    0",
                f"              Offset:          {offset}", f"              Segment:         {section}",
                "              Flags:           [  ]", f"              DisplayName:     {name}",
                "          - Kind:            S_END", "            ScopeEndSym:     {}"]
    for section, offset, name in data:
        out += ["          - Kind:            S_LDATA32", "            DataSym:", "              Type:            0",
                f"              Offset:          {offset}", f"              Segment:         {section}",
                f"              DisplayName:     {name}"]
    return out


def point_at_empty_stream(pdb: Path) -> None:
    """yaml2pdb leaves the symbol-record stream number at 0xFFFF, which the
    delinker's reader refuses; give it a stream that exists and is empty."""
    dump = subprocess.run(["llvm-pdbutil", "dump", "--streams", str(pdb)], capture_output=True, text=True,
                          check=True).stdout
    empty = re.search(r"Stream\s+(\d+)\s+\(\s*0 bytes\)", dump)
    if empty is None:
        raise SystemExit("[delink] the synthetic PDB has no empty stream")
    data = bytearray(pdb.read_bytes())
    block, = struct.unpack_from("<I", data, 32)
    size, _, root = struct.unpack_from("<III", data, 44)
    blocks = [struct.unpack_from("<I", data, root * block + 4 * i)[0] for i in range(-(-size // block))]
    directory = b"".join(data[number * block:(number + 1) * block] for number in blocks)
    count, = struct.unpack_from("<I", directory)
    sizes = struct.unpack_from(f"<{count}i", directory, 4)
    before = sum(-(-size // block) for size in sizes[:3] if size > 0)
    dbi, = struct.unpack_from("<I", directory, 4 + 4 * count + 4 * before)
    struct.pack_into("<H", data, dbi * block + 0x14, int(empty[1]))
    pdb.write_bytes(data)


def write(image: Pe, band: Band, pdb: Path) -> None:
    names, units = symbols(image, band), defaultdict(list)
    for function in tables.functions():
        units[tables.unit_of(function.rva)].append((*place(image, function.rva), function.size, names[function.rva]))
    for rva in sorted(band.stubs):
        units["_exceptions"].append((*place(image, rva), STUB, names[rva]))
    data = sorted((*place(image, rva), name) for rva, name in names.items() if not image.in_text(rva))
    lines = [HEAD]
    for unit in units:
        lines += module(unit, units[unit], [])
    lines += module("_data", [], data)
    lines += ["StringTable:", *(f"  - '{ENGINE}{unit}.c'" for unit in [*units, "_data"]), ""]
    source = pdb.with_suffix(".yaml")
    source.parent.mkdir(parents=True, exist_ok=True)
    source.write_text("\n".join(lines))
    subprocess.run(["llvm-pdbutil", "yaml2pdb", "-pdb", str(pdb), str(source)], check=True)
    point_at_empty_stream(pdb)
