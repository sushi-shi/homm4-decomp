"""homm4.sema.clues - lengths of a difference to the debug build of 2002 that had one cause wherever somebody found it.

The rules of thumb (homm4.sema.thumb) explain a length without another statement. Those in TEXT name a statement to try first. Three causes
are no difference that we could find in the source:

    line        3 bytes at an assertion: its line was below 128 there and is not here, or the other way round. A push of one byte or of four
    listener    one call and 47 or 48 bytes that 2002 lacks: the base t_adventure_frame_listener, which the dialogs have only in Complete
    argument    4 bytes that 2002 lacks for each call that hands on a parameter which the function has only in Complete
"""
from __future__ import annotations

from typing import TYPE_CHECKING

import capstone
from capstone import x86

if TYPE_CHECKING:
    from homm4.sema.shape import Row, Stretch

DECODER = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
DECODER.detail = True
PARAM, NESTING, LOCAL, ROWS, CONSTANT, PLAYERS, ASSERTION, LISTENER = "param", "nesting", "local", "rows", "constant", "players", "assertion", "listener"
TEXT = {
    PARAM: "10 bytes more, or 6 with a short jump, in a condition: one more `&& param != 0`. The release drops it where the function has returned for it",
    NESTING: "1 byte at the first condition that differs. Fewer: the body stands inside the condition (`je` over it, 6 bytes). "
             "More: the test ends in return or continue (`jne` and `jmp`, 7 bytes)",
    LOCAL: "3 bytes in front of the first call: one local more or fewer, often one variable for two loops",
    ROWS: "7 bytes more where a loop begins: `offset.column = 0;` in front of `for (offset.column = 0; ...)`",
    CONSTANT: "7 bytes more elsewhere: `int const k_x = N;` in the function",
    PLAYERS: "two calls more of 7 bytes at get_player(i): `*m_map->get_players()[i]`",
    ASSERTION: "one call more and 26 to 33 bytes: an assertion. 26 or 29 for a local or `false`, 28 or 31 for the first member of a parameter, 29 or 32 "
               "for another member; the higher number is a line above 127",
    LISTENER: "the base t_adventure_frame_listener, only in Complete, and something else besides",
}
ARGUMENT = "argument"
LISTENERS = ("??0t_adventure_frame_listener@@", "??1t_adventure_frame_listener@@")


def line_only(code: bytes, call: int, more: int) -> bool:
    """`call` is the field of our call of _assert(text, file, line). Whether 2002's line has the other length."""
    push = call - 1 - 10                    # e8, and two pushes of an address in front of it
    if push >= 5 and code[push - 5] == 0x68 and 128 <= int.from_bytes(code[push - 4:push], "little") < 0x8000:
        return more == -3
    return push >= 2 and code[push - 2] == 0x6a and more == 3


def jumps(code: bytes, start: int, end: int) -> tuple[bool, bool]:
    """Whether the stretch has a condition, and whether a loop begins in it: `mov [ebp-x], 0`, `jmp` over the step."""
    condition = loop = zero = False
    for one in DECODER.disasm(code[start:end], start):
        condition |= one.mnemonic.startswith("j") and one.mnemonic != "jmp"
        loop |= zero and one.mnemonic == "jmp"
        zero = (one.mnemonic == "mov" and one.operands[0].type == x86.X86_OP_MEM and one.operands[1].type == x86.X86_OP_IMM
                and one.operands[1].imm == 0)
    return condition, loop


def of(place: Stretch, code: bytes, first: bool) -> str:
    """The clue of one place that differs; `first`: the first one of its function."""
    names = [name for _, name in place.here]
    if any(name.startswith(LISTENERS) for name in names) and len(names) == len(place.there) + 1:
        return LISTENER
    if len(place.there) == len(names) + 2 and any(name.startswith("?get_player@") for name in names) and place.there.count(7) >= 2:
        return PLAYERS
    if len(names) == 1 and len(place.there) == 2 and 26 <= place.more <= 33:
        # Behind the call of _assert stands `add esp, 12`, and then what we have in front of our call, or a part of it.
        return ASSERTION if place.there[0] >= place.more - 3 and place.there[1] >= 8 else ""
    if len(names) != len(place.there):
        return ""
    condition, loop = jumps(code, 0 if not place.start else place.start + 4, place.end - 1)
    if place.more == 7:
        return ROWS if loop else CONSTANT
    if not place.start and abs(place.more) == 3:
        return LOCAL
    if place.more in (6, 10) and condition:
        return PARAM
    return NESTING if first and abs(place.more) == 1 and condition else ""


def listener_alone(row: Row, places: list[Stretch]) -> bool:
    """Equal but for the base that only Complete has: its virtual table is set (9 bytes), its constructor or destructor called."""
    return (len(row.ours.calls) == len(row.debug.calls) + 1 and sum(place.more for place in places) in (-47, -48)
            and all(place.more < 0 for place in places) and sum(of(place, b"", False) == LISTENER for place in places) == 1)


def argument_alone(code: bytes, places: list[Stretch], new: set[int]) -> bool:
    """Equal but for `mov reg, [ebp+x]`, `push reg` at a call, where x is the place of a parameter that 2002 does not have."""
    def handed_on(place: Stretch) -> bool:
        found, last = 0, None
        for one in DECODER.disasm(code[place.start and place.start + 4:place.end - 1], 0):
            if one.mnemonic == "push" and last and one.operands[0].type == x86.X86_OP_REG and one.operands[0].reg == last:
                found += 1
            source = one.operands[1] if one.mnemonic == "mov" and one.operands[0].type == x86.X86_OP_REG else None
            last = (one.operands[0].reg if source is not None and source.type == x86.X86_OP_MEM and source.mem.base == x86.X86_REG_EBP
                    and source.mem.disp in new else None)
        return bool(found) and place.more == -4 * found and len(place.here) == len(place.there) == 1

    return bool(new) and bool(places) and all(map(handed_on, places))
