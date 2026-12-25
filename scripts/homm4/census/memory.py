"""homm4.census.memory - who gets the memory that a function asks for, read from the executable.

    push 0xb0
    call operator new           a new object, 0xb0 bytes          Made(size)
    mov  esi, eax
    ...                         the pointer goes through registers and the frame; add and lea move it inside of the object
    mov  ecx, esi
    call t_creature_stack()     a constructor at +0               Mark(offset 0, function)
    mov  [esi + 8], offset T    a virtual table at +8             Mark(offset 8, table)

    push offset ~t_key()  push offset t_key()  push 7  push 0x10  push eax
    call vector constructor iterator                              Array(size 0x10, function)

    mov eax, 0x2aaaaaab ; imul ecx ; sar edx, 3                   Division(0x30): the distance of two elements to their number
    lea eax, [eax + eax*2] ; shl eax, 4 ; push eax ; call new     Made(size 0x30 * the number)

One pass over the instructions of a function, in the order of their addresses. A jump forward takes the state along to its target;
where two paths meet, a value stays if both have it. The names of classes are the caller's matter.
"""
from __future__ import annotations

import re
from typing import NamedTuple

import capstone

from homm4.core import tables
from homm4.core.pe import Pe

REGISTERS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
MEMORY = re.compile(r"(?:(byte|word|dword|qword) ptr )?(?:\w\w:)?\[(.+)\]$")
TERM = re.compile(r"([+-]?)\s*([^\s+-]+)")
#: A smaller number is no factor for a division.
MAGIC = 1 << 24


class Object(NamedTuple):
    """A pointer into the memory of the `number`th new of the function."""
    number: int
    offset: int


class Number(NamedTuple):
    value: int
    site: int           # the instruction that has it


class Count(NamedTuple):
    """factor * something unknown + rest"""
    variable: int
    factor: int
    rest: int


Value = Object | Number | Count | None


class Mark(NamedTuple):
    at: int
    offset: int         # in the object
    target: int         # a virtual table, or a function that is called with the pointer in ecx
    call: bool


class Made(NamedTuple):
    at: int             # the call
    size: Value
    marks: list[Mark]


class Array(NamedTuple):
    at: int
    size: int
    site: int           # the instruction that pushes `function`
    function: int       # the constructor or destructor of an element


class Division(NamedTuple):
    at: int
    by: int


class Found(NamedTuple):
    made: list[Made]        # the first is the object of a member function itself: ecx at the entry
    touched: dict[int, int] # offset in it -> the first instruction that reads or writes there
    arrays: list[Array]
    divisions: list[Division]


class Place(NamedTuple):
    base: str | None
    index: str | None
    scale: int
    offset: int


def number(text: str) -> int | None:
    try:
        return int(text, 0)
    except ValueError:
        return None


def place(text: str) -> Place:
    base = index = None
    scale, offset = 1, 0
    for sign, term in TERM.findall(text):
        if (value := number(term)) is not None:
            offset += -value if sign == "-" else value
        elif "*" in term:
            index, _, factor = term.partition("*")
            scale = int(factor)
        elif base is None:
            base = term
        else:
            index = term
    return Place(base, index, scale, offset)


def plus(left: Value, right: Value, sign: int) -> Value:
    match left, right:
        case Object(which, offset), Number(value):
            return Object(which, offset + sign * value)
        case Count(variable, factor, rest), Number(value):
            return Count(variable, factor, rest + sign * value)
        case Count(variable, factor, rest), Count(other, by, more) if variable == other:
            return Count(variable, factor + sign * by, rest + sign * more)
    return None


class State:
    """Registers and frame. A place of the frame is counted from the stack pointer at the entry."""

    def __init__(self):
        self.registers: dict[str, Value] = {}
        self.frame: dict[int, Value] = {}
        self.stack = 0
        self.ebp: int | None = None         # where it points, when it serves the frame

    def copy(self) -> State:
        new = State()
        new.registers, new.frame, new.stack, new.ebp = dict(self.registers), dict(self.frame), self.stack, self.ebp
        return new

    def meet(self, other: State) -> None:
        """What both paths have. A zero gives way: `p = new x` leaves it when there is no memory, max(0, n) has it, too."""
        for mine, theirs in ((self.registers, other.registers), (self.frame, other.frame)):
            for key in mine.keys() | theirs.keys():
                one, two = mine.get(key), theirs.get(key)
                if isinstance(one, Number) and one.value == 0 and two is not None:
                    mine[key] = two
                elif one != two and not (isinstance(two, Number) and two.value == 0):
                    mine.pop(key, None)


class Reader:
    """The functions of the executable. `new`, `helpers`, `constructors` and `virtual` are RVAs: operator new, the array helpers of
    the compiler, all constructors, all virtual tables. A helper takes the address, the size and the number of the elements, then
    a constructor or destructor."""

    def __init__(self, image: Pe, new: int, helpers: set[int], constructors: set[int], virtual: set[int]):
        self.image, self.new, self.helpers, self.constructors, self.tables = image, new, helpers, constructors, virtual
        self.functions = {function.rva: function for function in tables.functions()}
        self.decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.taken: dict[int, int] = {}

    def lines(self, rva: int) -> list[tuple[int, str, list[str]]]:
        base = self.image.base
        code = self.image.read(rva, self.functions[rva].code)
        return [(at - base, name, operands.split(", ") if operands else [])
                for at, _, name, operands in self.decoder.disasm_lite(code, rva + base)]

    def takes(self, rva: int) -> int:
        """How much of the stack the function gives back itself."""
        if rva not in self.taken:
            self.taken[rva] = 0             # for one that calls itself
            for _, name, operands in self.lines(rva) if rva in self.functions else ():
                target = number(operands[0]) if operands else None
                if name == "ret":
                    self.taken[rva] = target or 0
                elif name == "jmp" and target is not None and not rva <= target - self.image.base < rva + self.functions[rva].size:
                    self.taken[rva] = self.takes(target - self.image.base)
        return self.taken[rva]

    def read(self, rva: int) -> Found:
        return Trace(self, rva).found


class Trace:
    def __init__(self, reader: Reader, rva: int):
        self.reader, self.base = reader, reader.image.base
        self.made, self.touched, self.state, self.variables = [Made(rva, None, [])], {}, State(), 0
        self.found = Found(self.made, self.touched, [], [])
        self.state.registers["ecx"] = Object(0, 0)
        self.lines, waiting, reached, pushed = reader.lines(rva), {}, True, 0
        for index, (at, name, operands) in enumerate(self.lines):
            if at in waiting:
                if reached:
                    self.state.meet(waiting[at])
                else:
                    self.state = waiting[at]
            elif not reached:
                self.state.registers, self.state.frame = {}, {}
            reached = True
            if name.startswith("j"):
                target = number(operands[0])
                if target is not None and target - self.base > at:
                    waiting.setdefault(target - self.base, self.state.copy())
                reached = name != "jmp"
            elif name == "ret":
                reached = False
            elif name == "call":
                self.call(at, operands[0], index, pushed)
                pushed = 0
            else:
                pushed += name == "push"
                if name != "lea":
                    self.touch(at, operands)
                self.step(at, name, operands, index)

    # values -----------------------------------------------------------------------------------------------------------

    def unknown(self) -> Count:
        self.variables += 1
        return Count(self.variables, 1, 0)

    def register(self, name: str | None) -> Value:
        if name not in REGISTERS:
            return None
        return self.state.registers.setdefault(name, self.unknown())

    def slot(self, where: Place) -> int | None:
        if where.index is None and where.base == "esp":
            return self.state.stack + where.offset
        if where.index is None and where.base == "ebp" and self.state.ebp is not None:
            return self.state.ebp + where.offset
        return None

    def value(self, operand: str, at: int) -> Value:
        if operand in REGISTERS:
            return self.register(operand)
        if (value := number(operand)) is not None:
            return Number(value, at)
        if (match := MEMORY.match(operand)) and match[1] == "dword" and (slot := self.slot(place(match[2]))) is not None:
            return self.state.frame.get(slot)
        return None

    def set(self, operand: str, value: Value) -> None:
        if operand in REGISTERS:
            self.state.registers[operand] = value or self.unknown()
            if operand == "ebp":
                self.state.ebp = None

    def address(self, where: Place) -> Value:
        """What `lea` gives."""
        if self.slot(where) is not None:
            return None
        index = self.register(where.index)
        if isinstance(index, Count):
            index = Count(index.variable, index.factor * where.scale, index.rest * where.scale)
        offset = Number(where.offset, 0)
        if where.index is None:
            return plus(self.register(where.base), offset, 1)
        return plus(index if where.base is None else plus(self.register(where.base), index, 1), offset, 1)

    # instructions -----------------------------------------------------------------------------------------------------

    def step(self, at: int, name: str, operands: list[str], index: int) -> None:
        state = self.state
        match name, operands:
            case "mov", ["ebp", "esp"]:
                state.registers.pop("ebp", None)
                state.ebp = state.stack
            case "mov", ["esp", "ebp"]:
                state.stack = state.stack if state.ebp is None else state.ebp
            case "mov", [target, source]:
                value = self.value(source, at)
                if match := MEMORY.match(target):
                    self.store(at, match, value)
                else:
                    self.set(target, value)
            case "push", [source]:
                value = self.value(source, at)
                state.stack -= 4
                state.frame[state.stack] = value
            case "pop", [target]:
                value = state.frame.get(state.stack)
                state.stack += 4
                self.set(target, value)
            case ("add" | "sub"), ["esp", source] if (value := number(source)) is not None:
                state.stack += value if name == "add" else -value
            case "lea", [target, source]:
                self.set(target, self.address(place(MEMORY.match(source)[2])))
            case ("add" | "sub"), [target, source] if target in REGISTERS:
                self.set(target, plus(self.register(target), self.value(source, at), 1 if name == "add" else -1))
            case ("shl" | "imul"), [target, *sources] if target in REGISTERS and sources:
                left, right = self.value([target, *sources][-2], at), self.value(sources[-1], at)
                if isinstance(left, Count) and isinstance(right, Number) and right.value < 1 << 16:
                    by = 1 << right.value if name == "shl" else right.value
                    self.set(target, Count(left.variable, left.factor * by, left.rest * by))
                else:
                    self.set(target, None)
            case "imul", [source]:
                self.divide(at, self.value(source, at), index)
            case "sar", [target, by] if target in REGISTERS and self.lines[index - 1][1:] and self.lines[index - 1][1] == "sub":
                if self.lines[index - 1][2][0] == target and 0 < number(by) < 12:
                    self.found.divisions.append(Division(at, 1 << number(by)))
                self.set(target, None)
            case "xor", [target, source] if target == source:
                self.set(target, Number(0, at))
            case ("cmp" | "test"), _:
                pass
            case "cdq", _:
                self.set("edx", None)
            case _, [target, *_]:
                self.set(target, None)

    def touch(self, at: int, operands: list[str]) -> None:
        for match in filter(None, map(MEMORY.match, operands)):
            where = place(match[2])
            if where.index is None and where.base in REGISTERS:
                target = plus(self.register(where.base), Number(where.offset, at), 1)
                if isinstance(target, Object) and target.number == 0:
                    self.touched.setdefault(target.offset, at)

    def store(self, at: int, match: re.Match, value: Value) -> None:
        where = place(match[2])
        if (slot := self.slot(where)) is not None:
            self.state.frame[slot] = value if match[1] == "dword" else None
        elif where.index is None and isinstance(value, Number) and value.value - self.base in self.reader.tables:
            target = plus(self.register(where.base), Number(where.offset, at), 1)
            if isinstance(target, Object):
                self.made[target.number].marks.append(Mark(at, target.offset, value.value - self.base, False))

    def divide(self, at: int, source: Value, index: int) -> None:
        """A division by a constant is a multiplication: `imul` by 2 ** (32 + shift) / divisor, then `sar edx, shift`."""
        magic = next((value.value for value in (source, self.register("eax"))
                      if isinstance(value, Number) and value.value > MAGIC), None)
        self.set("eax", None)
        self.set("edx", None)
        if magic is None:
            return
        shift = 0
        for _, name, operands in self.lines[index + 1:index + 5]:
            if name == "sar" and operands[0] == "edx":
                shift = number(operands[1])
                break
            if name in ("call", "imul", "jmp"):
                break
        divisor = round((1 << 32 + shift) / magic)
        if divisor > 1 and abs(magic * divisor - (1 << 32 + shift)) <= divisor + (1 << shift):
            self.found.divisions.append(Division(at, divisor))

    def call(self, at: int, operand: str, index: int, pushed: int) -> None:
        state, target, result = self.state, number(operand), None
        this = state.registers.get("ecx")
        if target is None:
            # A virtual function or an import: it gives its arguments back, or an instruction behind the call does.
            after = self.lines[index + 1] if index + 1 < len(self.lines) else (0, "", [])
            taken = 0 if after[1] == "add" and after[2][0] == "esp" or after[1:] == ("pop", ["ecx"]) else 4 * pushed
        else:
            target -= self.base
            taken = self.reader.takes(target)
            if target == self.reader.new:
                result = Object(len(self.made), 0)
                self.made.append(Made(at, state.frame.get(state.stack), []))
            elif target in self.reader.helpers:
                size, function = state.frame.get(state.stack + 4), state.frame.get(state.stack + 12)
                if isinstance(size, Number) and isinstance(function, Number):
                    self.found.arrays.append(Array(at, size.value, function.site, function.value - self.base))
            elif isinstance(this, Object) and target in self.reader.constructors:
                self.made[this.number].marks.append(Mark(at, this.offset, target, True))
                result = this
        for register in ("eax", "ecx", "edx"):
            self.set(register, None)
        self.set("eax", result)
        state.stack += taken
