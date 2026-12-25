"""homm4.sema.thumb - what can explain a difference to the debug build without another statement: a rule of thumb.

The map of 2002 has only distances. Some of their differences come from elsewhere, and they have typical lengths:

    signature   the callee, or a later call of the same statement, took an argument less or more: a push has 1 to 6 bytes
    class       the class was smaller: an offset of a member or of a virtual function takes 3 bytes more from 0x80 on
    frame       the frame was smaller, or a local lies on the other side of 0x80: 3 bytes for each mention
    constant    the function had one local more that is set to a number at once, `int const k = 5;`: 7 bytes and a place in the frame
    registers   1 or 2 bytes behind an earlier difference: the registers move on, and EAX has shorter forms

More than 5 times 3 bytes is taken for a statement. The length fits, which proves nothing. A place without such a word is the one to look at first.

In front of the first call stands the prologue, which reserves the frame and fills it (/GZ). Its bytes by the dwords of the frame, measured
on our own debug objects:

    dwords      1   2   3   4   5   6   7   8   9   10 and more
    bytes       8  17  24  20  23  26  29  32  35   21, or 19 if the function has no `this`; 6 more from 32 dwords on
                mov [ebp-x], 0cccccccch     mov eax, 0cccccccch; mov [ebp-x], eax     rep stosd

A fourth dword makes the function shorter, and from the tenth on another one does not show. So 3 bytes more in front of the first call are
a local that nobody reads where our frame has 4 to 8 dwords, but a constant where it has 3. `homm4 debug-map --open` marks the notes that
say otherwise.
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


def room(words: int, this: bool) -> int:
    """The bytes that reserve and fill a frame of so many dwords."""
    if words < 2:
        return 8 * words
    if words < 4:
        return 3 + 7 * words
    if words < 10:
        return 8 + 3 * words
    return 19 + 2 * this + 6 * (words >= 32)        # `this` comes in ECX, which counts for rep stosd: push ecx, pop ecx


def frame(code: bytes) -> tuple[int, bool] | None:
    """The dwords of the frame, and whether the function has a `this`. None for one that asks _chkstk for its room."""
    words, this, filled = 0, False, False
    for one in DECODER.disasm(code[:160], 0):
        to = one.operands[0] if one.operands else None
        if one.mnemonic == "sub" and to.type == x86.X86_OP_REG and to.reg == x86.X86_REG_ESP:
            words = one.operands[1].imm // 4
        elif one.mnemonic == "push" and one.op_str == "ecx" and one.address in (3, 0x18):       # 0x18: behind the exception frame
            words = 1
        elif one.mnemonic == "mov" and one.op_str.endswith(", ecx") and to.type == x86.X86_OP_MEM and to.mem.base == x86.X86_REG_EBP:
            this = True                             # the first thing behind the prologue
            break
        elif "0xcccccccc" in one.op_str or one.mnemonic.startswith("rep"):
            filled = True
        elif one.mnemonic == "call" and not filled and words == 0:
            return None
        elif filled and not (one.mnemonic in ("mov", "pop") and (one.op_str.endswith(", eax") or one.op_str == "ecx")):
            break
    return words, this


def prologue(code: bytes, more: int) -> str:
    """Why 2002 can have `more` bytes in front of the first call, by the length of the prologue."""
    words, this = frame(code)
    if any(room(other, this) - room(words, this) == more for other in range(1, 32) if other != words):
        return "frame"
    return "constant" if more in [room(words + count, this) - room(words, this) + 7 * count for count in (1, 2, 3)] else ""


def reason(code: bytes, start: int, end: int, more: int, changed: Sequence[bool], behind: bool) -> str:
    """Why 2002 can have `more` bytes in this stretch with as many calls: "" if none of the rules fits. `changed` says of the call at its end
    and of the next ones whether 2002 has the function with other parameters, `behind` that something in front of it differs already."""
    member, away, near = far(code, start, end)
    times, rest = divmod(abs(more), 3)
    near_frame = not start and (found := frame(code)) is not None and found[0] < 20      # some locals more, and all are still near
    if changed and changed[0] and abs(more) <= 24 or any(changed) and abs(more) <= 7:
        return "signature"
    if near_frame and not (more < 0 and member):
        return prologue(code, more)
    rest = rest or times > 5
    if not rest and more < 0 and times <= member:
        return "class"
    if not rest and (more < 0 and times <= away or more > 0 and times <= near):
        return "frame"
    if not rest and more < 0 and times <= member + away:
        return "class and frame"
    return "registers" if behind and abs(more) <= 2 else ""
