"""homm4.core.names_in_front - a copy of the compiler that is told how many names more stood in front of a source.

    C1XX.DLL                                          its copy for a source that the table names
    | .data   the next name gets the number 21 |      | .data   the next name gets the number 21 + more |
    | .text   read the state out of the .pch   |      | .text   read the state, call told               |
    |         ...                              |      |         ...                                     |
    |                                          |      | told:   the number of the next name += more     |

The first pass of Visual C++ 6.0 numbers every name that it meets, and the second pass finds a variable through one of 64 lists, by
that number. A few functions have two loads or two registers whose order follows from the list, so they are the original's only for
some counts of the names in front of them. The names of most headers are not known, so the count is not the original's, and no
source can say it. The table says it: a source, and how many names more the compiler counts before its first own name.

Without a precompiled header the pass begins to count with a number in its data. With one it takes its whole state out of the .pch, the
count too, and the copy adds behind that. Nothing else is told: no name is declared, no memory is taken, and no line moves. So the code
is that of a source with so many names more behind its first include, and everything else in the object stays where it is.

Everything that compiles with the table uses this file, so two such builds cannot differ.
"""
from __future__ import annotations

import hashlib
import os
import shutil
import struct
from pathlib import Path

from homm4.core import tsv

TABLE = "names-in-front.tsv"
PERIOD = 64                             # of the lists: so many more names, and every order is the same again
#: C1XX.DLL 12.00.8964, the one of Service Pack 5.
FIRST_PASS, SHA256 = "C1XX.DLL", "f014b3bee650224adf6cb44e51f0eeac5abbf5da666fa299d5250b2f3d1937c6"
#: The number of the next name, and what it is before the pass has read anything.
NEXT, FIRST = 0xD7BA0, 21
#: Behind the `fread` that takes the state out of the .pch: and ebx, 1; shl ebx, 0fh. No address stands in these six bytes.
READ, THERE = 0x49786, bytes.fromhex("83e301c1e30f")
#: The empty end of .text, where the added code goes.
FREE = 0xBDEE0
#: Where .text and .data lie in memory and in the file.
TEXT, DATA = (0x1000, 0x600), (0xD7000, 0xD6200)


def read(table: Path) -> dict[str, int]:
    """Source without its ending -> so many names more."""
    return {row["unit"]: int(row["names"]) for row in tsv.read(table)} if table.is_file() else {}


def told(more: int) -> bytes:
    """The added code. It finds the number by its distance, so it works wherever the DLL lies."""
    here = FREE + len(THERE) + 6                                # what the call pushes
    return (THERE + bytes.fromhex("50e80000000058")             # the two instructions; push eax; call the next one; pop eax
            + bytes.fromhex("8180") + struct.pack("<iI", NEXT - here, more)     # add dword ptr [eax + distance], more
            + bytes.fromhex("58c3"))                            # pop eax; ret


def first_pass(stock: bytes, more: int) -> bytes:
    if hashlib.sha256(stock).hexdigest() != SHA256:
        raise SystemExit("[names-in-front] this C1XX.DLL is not version 12.00.8964, that of Service Pack 5")
    data, code = bytearray(stock), told(more)
    read_at, free, next_ = (rva - base + raw for rva, (base, raw) in ((READ, TEXT), (FREE, TEXT), (NEXT, DATA)))
    if data[read_at:read_at + len(THERE)] != THERE or any(data[free:free + len(code)]) or struct.unpack_from("<I", data, next_)[0] != FIRST:
        raise SystemExit("[names-in-front] C1XX.DLL has other bytes at the places of the change")
    struct.pack_into("<I", data, next_, FIRST + more)
    data[free:free + len(code)] = code
    data[read_at:read_at + len(THERE)] = b"\xE8" + struct.pack("<i", FREE - (READ + 5)) + b"\x90"
    return bytes(data)


def compiler(stock: Path, folder: Path, more: int) -> Path:
    """CL.EXE in a copy of the folder `stock`, below `folder`, that counts so many names more."""
    files = {path.name.upper(): path for path in stock.iterdir() if path.suffix.lower() == ".dll" or path.name.lower() == "cl.exe"}
    place, wanted = folder / str(more), first_pass(files[FIRST_PASS].read_bytes(), more)
    if place.is_dir():
        if (place / FIRST_PASS).read_bytes() == wanted:
            return place / "CL.EXE"
        shutil.rmtree(place)                                    # made by another version of this file
    fresh = folder / f".{more}.{os.getpid()}"                   # several compiles may want it at once
    shutil.rmtree(fresh, ignore_errors=True)
    fresh.mkdir(parents=True)
    for name, path in files.items():
        shutil.copyfile(path, fresh / name)
    (fresh / FIRST_PASS).write_bytes(wanted)
    try:
        fresh.rename(place)
    except OSError:                                             # another one was faster
        shutil.rmtree(fresh)
    return place / "CL.EXE"
