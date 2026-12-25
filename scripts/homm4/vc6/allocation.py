"""homm4.vc6.allocation - which register and which place in the frame each value got, and why.

The trace of tools/vc6/shim.c has a line for each event, its fields parted by tabs. A register is 1 EAX, 2 ECX, 3 EDX,
4 EBX, 6 EBP, 7 ESI, 8 EDI; a GROUP is its number, weight, the registers that are left for it, and those that it is
copied to or from, with a count. A VARIABLE is its symbol, kind (3 a value without a name, 4 local, 5 parameter,
13 constant), and its name or number.

    function   /Ot, NAME
    block      group, priority so far, factor of the block, references in it or -1, line    the group lives in a block
    next       group, priority, place of its last definition, weight, flags                 the first of the list is taken
    kept       group, line                                  it may have no byte register: a value at the line needs one
    group      class, priority, place, uses, GROUP, VARIABLE                                it is to get a register
    near       GROUP                                                                        one that lives at the same time
    chosen     group, register, cost of each register
    request    symbol, temporary, wanted register, next scratch register, registers in use, registers it cannot have
               for a value that lives inside one statement
    bound      temporary, register
    free       for a byte, place of the last one found, places to look at, registers used so far, registers in use here
    split      register, symbol                            a value of memory is taken out of an instruction into it
    value      number, flags, bytes, references, numbers of those that live at the same time, VARIABLE
    bins       flags of the body, bins of parameters, bytes; then a line for each:    bin   bytes, references, values
    code       offset, line, opcode, operands                                               an instruction is written
    pair       line, opcode, OPERAND, OPERAND              an operation of two operands is made

The operand with the larger rank is evaluated first. An OPERAND is its rank, what it is (v a variable or parameter,
a the address of one, c the result of a call, e the value of an expression that the function uses again, l a load through
such a value, - something else), the number of its symbol and the name of the variable or of the function.

The rules stand in docs/vc6/registers.md, and `homm4 vc6 check` proves them.
"""
from __future__ import annotations

from collections import Counter
from dataclasses import dataclass, field

from homm4.core.project import sources
from homm4.vc6 import places, shim

NAMES = {0: "none", 1: "EAX", 2: "ECX", 3: "EDX", 4: "EBX", 5: "ESP", 6: "EBP", 7: "ESI", 8: "EDI"}
BYTE = {1, 2, 3, 4}                     # the registers that can hold a byte
LAST_CHOICE = 100                       # a register costs this times the weight of a group that can have no other one
SORTED_FROM = 0x80                      # a frame with more bytes of values has its bins sorted
PUT_BACK, READY = 0x40, 4               # flags of a group
LARGE_BY_ESP = 0x70                     # a frame by ESP with so many bytes leaves the places of the parameters alone
COMMUTATIVE = {0x16D: "+", 0x16F: "*", 0x172: "&", 0x173: "|"}      # opcodes of pairs
PARAMETER, CONSTANT, UNSHARED = 5, 13, 4    # kinds of a value; flag of a value that keeps a place for itself
ESP_FRAME, KEEPS_PARAMETERS, REALIGNED = 0x10, 0x40, 0x600000       # flags of a body


@dataclass(frozen=True)
class Variable:
    symbol: str
    kind: int
    name: str


@dataclass(frozen=True)
class Group:
    number: int
    weight: int
    left: tuple[int, ...]               # registers
    copies: tuple[tuple[int, int], ...]     # register, count


@dataclass
class Choice:
    """A group gets its register."""
    kind: int
    priority: int
    place: int
    uses: int
    group: Group
    variable: Variable
    near: list[Group]
    costs: list[int]
    register: int


@dataclass
class Request:
    """A temporary of one instruction gets its register."""
    symbol: str
    temporary: int
    wanted: int
    cursor: int
    used: tuple[int, ...]
    barred: tuple[int, ...]
    register: int = 0


@dataclass
class Split:
    """A value of memory that an instruction used gets a register of its own."""
    symbol: str
    byte: bool
    used: tuple[int, ...]
    busy: tuple[int, ...]
    register: int
    look: int                           # number of the look for a free register


@dataclass
class Value:
    """A value in the frame."""
    number: int
    flags: int
    bytes: int
    references: int
    near: frozenset[int]
    variable: Variable


@dataclass
class Bin:
    """A place in the frame, for values that do not live at the same time."""
    bytes: int
    references: int
    values: set[int]
    near: set[int] = field(default_factory=set)


@dataclass(frozen=True)
class Operand:
    rank: int                           # demand, cost (a byte each), hash (two bytes)
    what: str
    number: int
    name: str

    def hash(self, more: int = 0) -> int:
        """The last part of the rank if so many symbols of its kind stood further in front."""
        if self.what == "c":                # the function, and the arguments in the rest
            return self.rank - folded(self.number) + folded(self.number + more) & 0xFFFF
        if self.what == "e":
            return expression_hash(self.number + more)
        if self.what == "l":                # the value of its address, and the rest
            return self.rank + (expression_hash(self.number + more) - expression_hash(self.number) << 8) & 0xFFFF
        return variable_hash(self.number) if self.what == "v" else self.rank & 0xFFFF


@dataclass(frozen=True)
class Pair:
    """The two operands of an operation."""
    line: int
    opcode: int
    first: Operand
    second: Operand


@dataclass
class Function:
    name: str
    fast: bool
    choices: list[Choice] = field(default_factory=list)
    requests: list[Request] = field(default_factory=list)
    splits: list[Split] = field(default_factory=list)
    looks: int = 0              # for a free register
    values: list[Value] = field(default_factory=list)
    bins: list[Bin] = field(default_factory=list)
    by_esp: bool = False
    largest_step: int = 4       # of the places in the frame
    blocks: dict[int, list[tuple[int, int, int]]] = field(default_factory=dict)     # group -> factor, references, line
    kept: dict[int, int] = field(default_factory=dict)              # group without byte registers -> line that needs one
    code: list[tuple[int, int, int, list[str]]] = field(default_factory=list)       # offset, line, opcode, operands
    pairs: list[Pair] = field(default_factory=list)


def folded(number: int) -> int:
    return (number & 0xFFFF) ^ number >> 16


def variable_hash(number: int) -> int:
    """The last part of the rank of a variable."""
    return (folded(number) << 5 | folded(number) >> 11) & 0xFFFF


def expression_hash(number: int) -> int:
    """The same for the value of an expression."""
    return folded(number) << 6 & 0xFFFF


def _numbers(text: str) -> tuple[int, ...]:
    return tuple(map(int, text.split()))


def _group(fields: list[str]) -> Group:
    return Group(int(fields[0]), int(fields[1]), _numbers(fields[2]),
                 tuple(tuple(map(int, one.split(":"))) for one in fields[3].split()))


def _variable(fields: list[str]) -> Variable:
    return Variable(fields[0], int(fields[1]), fields[2].removeprefix("_"))


def order(compiler: str) -> tuple[int, ...]:
    """The registers in the order in which they are tried."""
    at = places.place(compiler, "C2.DLL", "initialRegisterPreferenceOrder").rva
    image, found = places.dll(compiler, "C2.DLL"), []
    while register := image.dword(at + 4 * len(found)):
        found.append(register)
    return tuple(found)


class Replay:
    """Works out each choice from what the compiler had before it, and notes where it did something else."""

    def __init__(self, text: str, order_: tuple[int, ...]):
        self.rows = [line.split("\t") for line in text.splitlines()]
        self.at, self.order = 0, order_
        self.functions: list[Function] = []
        self.wrong: list[str] = []
        self.count: Counter = Counter()
        while row := self.take("function"):
            self.functions.append(Function(row[1], row[0] == "1"))
            self.function(self.functions[-1])
        if self.rows[self.at:] != [["end"]]:
            raise SystemExit(f"[vc6] the trace of the registers has an unexpected event: {self.rows[self.at]}")

    def take(self, event: str) -> list[str] | None:
        if self.rows[self.at][0] != event:
            return None
        self.at += 1
        return self.rows[self.at - 1][1:]

    def expect(self, holds: bool, text: str) -> None:
        if not holds:
            self.wrong.append(f"{self.functions[-1].name}: {text}")

    def function(self, one: Function) -> None:
        self.priority: dict[int, int] = {}          # of each group, as the blocks add up
        self.left: dict[int, set[int]] = {}         # registers that its neighbours left for each group
        self.last: tuple[int, int, int] | None = None
        self.waiting: set[int] = set()
        self.cut = False
        self.weightless: set[int] = set()           # constants that a register would not save anything
        while True:
            if row := self.take("block"):
                self.block(one, *map(int, row))
            elif row := self.take("next"):
                self.next(*map(int, row[:4]), int(row[4], 16))
            elif row := self.take("kept"):
                self.kept(one, *map(int, row))
            elif row := self.take("group"):
                self.choice(one, row)
            elif row := self.take("request"):
                self.request(one, row)
            elif row := self.take("free"):
                self.free(one, row)
            elif row := self.take("bound"):
                self.count["bound without a request"] += 1
            elif row := self.take("value"):
                one.values.append(Value(int(row[0]), int(row[1], 16), int(row[2]), int(row[3]),
                                        frozenset(_numbers(row[4])), _variable(row[5:])))
            elif row := self.take("bins"):
                self.bins(one, int(row[0], 16), *map(int, row[1:]))
            elif row := self.take("code"):
                one.code.append((int(row[0]), int(row[1]), int(row[2], 16), row[3:]))
            elif row := self.take("pair"):
                self.pair(one, row)
            else:
                break
        self.homes(one)

    # ---- the operands of expressions

    def pair(self, one: Function, row: list[str]) -> None:
        pair = Pair(int(row[0]), int(row[1], 16), *(Operand(int(rank, 16), what, int(number), name.removeprefix("_"))
                                                    for rank, what, number, name in (row[2:6], row[6:10])))
        for operand in (pair.first, pair.second):
            if operand.what in ("v", "e") and operand.rank >> 16:
                self.count["variables ranked" if operand.what == "v" else "values ranked"] += 1
                self.expect(operand.rank & 0xFFFF == operand.hash(),
                            f"{operand.name or 'a value'} with the number {operand.number} has the hash {operand.rank & 0xFFFF:#x}")
        if pair.opcode in COMMUTATIVE:
            self.count["pairs"] += 1
            self.count["pairs by hash"] += pair.first.rank >> 16 == pair.second.rank >> 16
            self.expect(pair.first.rank >= pair.second.rank, f"line {pair.line}: the smaller operand of a pair comes first")
        one.pairs.append(pair)

    # ---- the groups

    def block(self, one: Function, group: int, before: int, factor: int, references: int, line: int) -> None:
        if self.last is not None:                   # a value was cut in two: some groups are new, some are looked at again
            self.left, self.last = {}, None
            self.cut = True
        if before == 0 and self.priority.get(group):
            self.priority[group] = 0
            one.blocks[group] = []
        self.count["blocks"] += 1
        self.expect(before == self.priority.get(group, 0), f"group {group} has priority {before}, not {self.priority.get(group, 0)}")
        self.priority[group] = before + factor * references
        one.blocks.setdefault(group, []).append((factor, references, line))

    def kept(self, one: Function, group: int, line: int) -> None:
        """No byte register for the group: the last free one is for a value that needs it."""
        self.count["byte registers kept"] += 1
        one.kept.setdefault(group, line)
        if group in self.left:
            self.left[group] -= BYTE

    def next(self, group: int, priority: int, place: int, weight: int, flags: int) -> None:
        """The list goes by priority, then by place, the largest first; of equal ones, the higher number."""
        self.count["taken"] += 1
        if weight == 0:
            self.weightless.add(group)
        if flags & PUT_BACK:                        # once, at the end, with the priority that it finds there
            self.count["put back"] += 1
            self.priority[group] = priority
        else:
            if self.last is not None:
                self.expect((priority, place) <= self.last[:2], f"group {group} with {priority}, {place} comes behind one with {self.last}")
                if (priority, place) == self.last[:2] and group != self.last[2] and not self.cut:
                    self.count["equal groups"] += 1
                    self.expect(group < self.last[2], f"group {group} comes behind its equal {self.last[2]}")
            if not flags & READY:
                if group in self.waiting:           # behind the groups that its definition reads
                    self.count["waited"] += 1
                    self.priority[group] = priority
                self.waiting.add(group)
        self.last = priority, place, group

    def choice(self, one: Function, row: list[str]) -> None:
        near = []
        while other := self.take("near"):
            near.append(_group(other))
        chosen = self.take("chosen")
        if chosen is None:
            raise SystemExit(f"[vc6] {one.name}: the trace has no register for group {row[4]}")
        choice = Choice(*map(int, row[:4]), _group(row[4:8]), _variable(row[8:]), near, list(_numbers(chosen[2])), int(chosen[1]))
        group = choice.group
        self.count["groups"] += 1
        if choice.variable.kind == CONSTANT and group.number in self.weightless and group.number in self.left:       # its one chance: where it is copied to
            self.left[group.number] = set(next(([copy] for copy, _ in group.copies if copy in self.left[group.number]), []))
        self.expect(choice.priority == self.priority.get(group.number), f"priority of {group.number}: {choice.priority}, not {self.priority.get(group.number)}")
        for other in (group, *near):
            left = self.left.setdefault(other.number, set(other.left))
            self.count["sets"] += 1
            self.expect(left == set(other.left), f"group {other.number} may have {other.left}, not {left}")
            self.left[other.number] = set(other.left)
        costs = expected_costs(group, near)
        self.expect(costs == choice.costs, f"costs of {group.number}: {choice.costs}, not {costs}")
        register = min((one for one in self.order if one in group.left), key=costs.__getitem__, default=0)
        self.expect(register == choice.register, f"group {group.number} gets {choice.register}, not {register}")
        for other in near:
            self.left[other.number].discard(choice.register)
        one.choices.append(choice)

    # ---- the temporaries

    def request(self, one: Function, row: list[str]) -> None:
        request = Request(row[0], *map(int, row[1:4]), _numbers(row[4]), _numbers(row[5]))
        bound = self.take("bound")
        self.expect(bound is not None and int(bound[0]) == request.temporary, f"temporary {request.temporary} gets no register")
        request.register = int(bound[1]) if bound else 0
        one.requests.append(request)
        free = [one for one in self.order if one not in request.used and one not in request.barred]
        scratch = self.order[:3]
        turn = [one for one in scratch[request.cursor:] + scratch[:request.cursor] if one in free]
        if request.wanted in free:
            how, register = "wanted", request.wanted
        elif one.fast and turn:
            how, register = "in turn", turn[0]
        elif free:
            how, register = "first free", free[0]
        else:
            how, register = "taken from another value", request.register
        self.count["temporaries"] += 1
        self.count[how] += 1
        self.expect(register == request.register, f"temporary {request.temporary} gets {request.register}, not {register} ({how})")

    def free(self, one: Function, row: list[str]) -> None:
        byte, last, count = map(int, row[:3])
        used, busy = _numbers(row[3]), _numbers(row[4])
        self.count["free"] += 1
        while found := self.take("split"):
            split = Split(found[1], bool(byte), used, busy, int(found[0]), one.looks)
            self.count["split"] += 1
            register = free_register(self.order, last, count, split)
            self.expect(register == split.register, f"a value of memory gets {split.register}, not {register}")
            one.splits.append(split)
        one.looks += 1

    # ---- the frame

    def bins(self, one: Function, flags: int, fixed: int, size: int) -> None:
        one.by_esp = bool(flags & (ESP_FRAME | REALIGNED))
        one.largest_step = 8 if flags & REALIGNED else 4
        while row := self.take("bin"):
            one.bins.append(Bin(int(row[0]), int(row[1]), set(_numbers(row[2]))))
        found = frame(one.values, flags)
        self.count["values"] += len(one.values)
        self.count["bins"] += len(one.bins)
        self.expect([bin.values for bin in found] == [bin.values for bin in one.bins],
                    f"bins {[bin.values for bin in one.bins]}, not {[bin.values for bin in found]}")


    def homes(self, one: Function) -> None:
        """The places of the bins, from those that the written code shows."""
        shown = {fields[3]: int(fields[2]) for *_, operands in one.code
                 for fields in map(str.split, operands) if fields[1] == "s"}
        values = {value.number: value for value in one.values}
        place: int | None = None
        for bin in reversed(one.bins) if one.by_esp else one.bins:
            fixed = any(values[number].variable.kind == PARAMETER for number in bin.values)
            starts = {shown[symbol] - (0 if one.by_esp else bin.bytes - value.bytes)
                      for value in map(values.get, bin.values) if (symbol := value.variable.symbol) in shown}
            if not fixed and place is not None:
                place = -upward(bin.bytes - place, bin.bytes, one.largest_step)
                starts and self.expect(starts == {place}, f"bin {bin.values} at {starts}, not {place}")
            elif starts:
                self.expect(len(starts) == 1, f"bin {bin.values} at {starts}")
                place = place if fixed else min(starts)
            self.count["places"] += len(starts) > 0


def upward(offset: int, bytes: int, largest_step: int) -> int:
    """The next offset that is good for a value of so many bytes: a multiple of the next power of two."""
    step = min(1 << (bytes - 1).bit_length(), largest_step)
    return (offset + step - 1) // step * step


def free_register(order_: tuple[int, ...], last: int, count: int, split: Split) -> int:
    """Those that the function has used already go in turn; then any, in order."""
    turn = [at for at in (*range(last + 1, count), *range(last)) if at < len(order_)]
    places = [at for at in turn if order_[at] in split.used] + [*range(len(order_))]
    fits = [order_[at] for at in places if order_[at] not in split.busy and (not split.byte or order_[at] in BYTE)]
    return fits[0] if fits else 0


def expected_costs(group: Group, near: list[Group]) -> list[int]:
    """What each register costs the group: what the others would lose, less the copies that it saves."""
    costs = [0] * 9
    for register, count in group.copies:
        costs[register] -= count
    for other in near:
        if other.weight > 0:
            for register, count in other.copies:
                if register in other.left:
                    costs[register] += count
            if len(other.left) == 1:
                costs[other.left[0]] += LAST_CHOICE * other.weight
    return costs


def frame(values: list[Value], flags: int) -> list[Bin]:
    """The bins, in the order in which they get their places."""
    everything = frozenset(value.number for value in values)
    near = {value.number: everything if value.flags & UNSHARED else value.near for value in values}
    fixed = [Bin(value.bytes + 3 & ~3, 0, {value.number}, set(near[value.number])) for value in values
             if value.variable.kind == PARAMETER]
    movable = [value for value in values if value.variable.kind != PARAMETER]
    bins = share(movable, near, [] if flags & (KEEPS_PARAMETERS | REALIGNED) else fixed)
    if (flags & (ESP_FRAME | REALIGNED) and any(len(bin.values) > 1 for bin in fixed)
            and sum(bin.bytes for bin in bins) >= LARGE_BY_ESP):
        fixed = []
        bins = share(movable, near, fixed)
    if sum(bin.bytes for bin in bins) > SORTED_FROM:
        arrange(bins, 0, len(bins) - 1)
    return fixed + bins


def share(values: list[Value], near: dict[int, frozenset[int]], fixed: list[Bin]) -> list[Bin]:
    """Put each value into the place of a parameter, into the last bin that takes it, or into a new one."""
    bins: list[Bin] = []

    def fits(value: Value, bin: Bin) -> bool:
        return value.number not in bin.near and not near[value.number] & bin.values

    for value in values:
        home = next((bin for bin in fixed if value.bytes <= bin.bytes and fits(value, bin)), None)
        if home is None:
            home = next((bin for bin in reversed(bins) if value.bytes <= 2 * bin.bytes and fits(value, bin)), None)
            if home is None:
                home = Bin(0, 0, set())
                bins.append(home)
            home.bytes = max(home.bytes, value.bytes)
            home.references += value.references
        home.values.add(value.number)
        home.near |= near[value.number]
    return bins


def arrange(bins: list[Bin], low: int, high: int) -> None:
    """By references for each byte, the most first. The compiler's own quicksort: equal ones do not keep their order."""
    while low < high:
        middle, end = (low + high) // 2, low
        bins[low], bins[middle] = bins[middle], bins[low]
        for at in range(low + 1, high + 1):
            if 1000 * bins[at].references // bins[at].bytes > 1000 * bins[low].references // bins[low].bytes:
                end += 1
                bins[end], bins[at] = bins[at], bins[end]
        bins[low], bins[end] = bins[end], bins[low]
        arrange(bins, low, end - 1)
        low = end + 1


def of(unit: str) -> Replay:
    return Replay((shim.capture(unit) / "registers.txt").read_text("latin-1"), order(sources()[unit].compiler))
