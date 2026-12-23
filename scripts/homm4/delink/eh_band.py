"""homm4.delink.eh_band - whose are the pieces of the exception band.

    function 0x401000   ... push offset stub
                                       |
    band   | funclet | funclet | ... | stub | int3 | funclet | ...
             state 0   state 1         `mov eax, offset FuncInfo ; jmp ___CxxFrameHandler`

The function that names a stub owns it, its FuncInfo and the funclets there.
"""
from __future__ import annotations

from bisect import bisect_right
from dataclasses import dataclass

from homm4.census.eh import STUB, Band
from homm4.core import tables
from homm4.core.pe import Pe


@dataclass(frozen=True)
class Piece:
    rva: int
    size: int
    owner: int          # the function
    state: int          # -1 for the stub


def owners(image: Pe, band: Band) -> dict[int, int]:
    """stub -> function, from the relocated field that holds the stub's address."""
    functions = tables.functions()
    starts = [function.rva for function in functions]
    found = {}
    for site in tables.relocs():
        if site < band.start and (stub := image.dword(site) - image.base) in band.stubs:
            function = starts[bisect_right(starts, site) - 1]
            if found.setdefault(stub, function) != function:
                raise SystemExit(f"[delink] functions {found[stub]:#x} and {function:#x} share the stub {stub:#x}")
    if lost := band.stubs.keys() - found.keys():
        raise SystemExit(f"[delink] no function names the stubs {', '.join(f'{rva:#x}' for rva in sorted(lost))}")
    return found


def pieces(image: Pe, band: Band) -> list[Piece]:
    owner = owners(image, band)
    order = sorted([*band.funclets, *band.stubs])
    states: dict[int, tuple[int, int]] = {}
    for stub in band.stubs.values():
        for state, (_, funclet) in enumerate(stub.states):
            if funclet:
                states.setdefault(funclet, (owner[stub.rva], state))
    found = []
    for rva, following in zip(order, [*order[1:], image.text.end]):
        if rva in band.stubs:
            found.append(Piece(rva, STUB, owner[rva], -1))
        else:
            found.append(Piece(rva, following - rva, *states[rva]))
    return found
