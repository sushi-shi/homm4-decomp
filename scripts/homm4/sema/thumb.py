"""homm4.sema.thumb - what can explain a difference to the debug build without another statement: a rule of thumb.

The map of 2002 has only distances. Some of their differences come from elsewhere, and they have typical lengths:

    signature   the callee, or a later call of the same statement, took an argument less or more: a push has 1 to 6 bytes
    class       the class was smaller: an offset of a member or of a virtual function takes 3 bytes more from 0x80 on
    frame       the frame was smaller, or a local lies on the other side of 0x80: 3 bytes for each mention
    registers   1 or 2 bytes behind an earlier difference: the registers move on, and EAX has shorter forms

More than 5 times 3 bytes is taken for a statement. The length fits, which proves nothing. A place without such a word is the one to look at first.
"""
from __future__ import annotations

from collections.abc import Sequence

import capstone
from capstone import x86

DECODER = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
DECODER.detail = True


def far(code: bytes, start: int, end: int) -> tuple[int, int, int]:
    """In the instructions from start to end: offsets of members from 0x80 on, mentions of locals further than 0x80, and nearer ones."""
    member = away = near = 0
    for one in DECODER.disasm(code, 0):
        if one.address >= end:
            break
        if one.address < start:
            continue
        for operand in one.operands:
            if operand.type == x86.X86_OP_MEM and operand.mem.base == x86.X86_REG_EBP:
                away += not -0x80 <= operand.mem.disp < 0x80
                near += -0x80 <= operand.mem.disp < 0
            elif operand.type == x86.X86_OP_MEM and operand.mem.base:
                member += 0x80 <= operand.mem.disp < 0x2000
            elif operand.type == x86.X86_OP_IMM and one.mnemonic in ("add", "sub") and 0x80 <= operand.imm < 0x2000:
                if one.operands[0].reg == x86.X86_REG_ESP:      # room for the locals, and its end
                    away += 1
                else:                                           # the address of a member
                    member += 1
    return member, away, near


def reason(code: bytes, start: int, end: int, more: int, changed: Sequence[bool], behind: bool) -> str:
    """Why 2002 can have `more` bytes in this stretch with as many calls: "" if none of the rules fits. `changed` says of the call at its end
    and of the next ones whether 2002 has the function with other parameters, `behind` that something in front of it differs already."""
    member, away, near = far(code, start, end)
    times, rest = divmod(abs(more), 3)
    if changed and changed[0] and abs(more) <= 24 or any(changed) and abs(more) <= 7:
        return "signature"
    rest = rest or times > 5
    if not rest and more < 0 and times <= member:
        return "class"
    if not rest and (more < 0 and times <= away or more > 0 and times <= near):
        return "frame"
    if not rest and more < 0 and times <= member + away:
        return "class and frame"
    return "registers" if behind and abs(more) <= 2 else ""
