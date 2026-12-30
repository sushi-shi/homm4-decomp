"""homm4.compare.normalize - give both objects of a unit the same names, so that objdiff can compare them.

    build/objdiff/base/<unit>.obj       names of the compiler     ?insert_commas@@..., $L123, ??_C@...
    build/objdiff/raw/<unit>.obj        names of the addresses    fn_401450, data_a49644, stub_8fc2b4
    build/gen/symbol_names.tsv          which name has which address
            |
            v
    build/objdiff/normalized/{base,target}/<unit>.obj      one section for each function of the unit's interval
    build/objdiff/findings/<unit>.tsv                      what could not be named, and what is missing or extra

Only the names in relocated fields change; the bytes between them are copied. A
reference is equal on both sides when it means the same address. What we cannot
prove keeps two different names and costs score:

    a name with an address      both sides show the main name of that address
    a string or real constant   equal when the executable holds the same bytes there; all-zero
                                constants prove nothing and need a row in config/retail/names.tsv
    $S, $E, $T, $SG             private numbers of the compiler. Where a pair of functions has its
                                relocations at the same offsets, the number stands for the address
                                there, if every use in the unit agrees
    exception handler           equal when the FuncInfo records and the funclets are equal
"""
from __future__ import annotations

import argparse
import re
import struct
from collections import defaultdict
from typing import NamedTuple

from homm4 import model
from homm4.census import eh
from homm4.compile import claims
from homm4.compile.cc import BASE
from homm4.core import coff, image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT
from homm4.delink.targets import FUNCLETS, RAW

NORMALIZED = ROOT / image.path("build/objdiff/normalized")
FINDINGS = ROOT / image.path("build/objdiff/findings")
PRIVATE = re.compile(r"\$[EST]G?\d+")
LITERAL = re.compile(r"\?\?_C@|__real@")
#: The end of a finding that proves no difference.
NAMELESS = ", which has no address"
#: What the compiler numbers: an initializer, the constructor and the destructor that it calls, the destructor of a local static.
NUMBERED = re.compile(r"_\$E\d+$")


class Fixup(NamedTuple):
    offset: int
    kind: int
    symbol: coff.Symbol
    addend: int


class Ours(NamedTuple):
    """A function of our object."""
    symbol: coff.Symbol
    data: bytes
    fixups: list[Fixup]


class Theirs(NamedTuple):
    """A function of the executable; its fixups name addresses."""
    rva: int
    data: bytes
    fixups: list[tuple[int, int, int, tuple[str, int]]]     # offset, kind, RVA, raw symbol and addend


def dword(data: bytes, at: int) -> int:
    return struct.unpack_from("<i", data, at)[0]


class Ourselves:
    """The compiler's object: its functions, constants and exception records."""

    def __init__(self, object_: coff.Coff):
        self.object = object_
        self.fields = [{fixup.offset: fixup.symbol for fixup in section.relocations} for section in object_.sections]
        weak = {}
        for symbol in object_.symbols:
            if symbol.storage == coff.WEAK:
                weak[symbol.name] = object_.by_index[int.from_bytes(symbol.aux[:4], "little")]
        self.weak = weak
        self.functions = [self.function(symbol) for symbol in object_.symbols
                          if symbol.type == coff.FUNCTION_TYPE and symbol.section > 0]

    def function(self, symbol: coff.Symbol) -> Ours:
        section = self.object.sections[symbol.section - 1]
        end = min([other.value for other in self.object.symbols if other.section == symbol.section
                   and other.type == coff.FUNCTION_TYPE and other.value > symbol.value], default=section.size)
        size = int.from_bytes(symbol.aux[4:8], "little")    # from /Zd; functions without a line have none
        if size:
            end = symbol.value + size
        else:
            last = max((fixup.offset + 4 for fixup in section.relocations if fixup.offset < end), default=0)
            while section.data[end - 1] == 0x90 and end > last:
                end -= 1
        data, fixups = bytearray(section.data[symbol.value:end]), []
        for fixup in sorted(section.relocations, key=lambda fixup: fixup.offset):
            if not symbol.value <= fixup.offset < end or fixup.symbol.name == "__except_list":
                continue
            offset, addend = fixup.offset - symbol.value, dword(section.data, fixup.offset)
            if fixup.kind == coff.REL32 and fixup.symbol is symbol:     # a call of itself, as the linker leaves it:
                struct.pack_into("<i", data, offset, addend - offset - 4)   # the delinker makes no relocation for it
            else:
                fixups.append(Fixup(offset, fixup.kind, fixup.symbol, addend))
        return Ours(symbol, bytes(data), fixups)

    def content(self, symbol: coff.Symbol) -> bytes | None:
        """The bytes of a constant without relocations."""
        if symbol.section <= 0:
            return None
        section = self.object.sections[symbol.section - 1]
        end = min([other.value for other in self.object.symbols if other.section == symbol.section
                   and other.value > symbol.value and other.storage in (coff.EXTERNAL, coff.STATIC)],
                  default=section.size)
        if any(symbol.value <= offset < end for offset in self.fields[symbol.section - 1]):
            return None
        return section.data[symbol.value:end] if section.data else bytes(end - symbol.value)

    def handler(self, label: coff.Symbol) -> tuple[list, list] | None:
        """(states, tries) behind `mov eax, offset FuncInfo ; jmp ___CxxFrameHandler`, as census.eh reads them."""
        table = self.fields[label.section - 1].get(label.value + 1)
        if table is None:
            return None
        data, fields = self.object.sections[table.section - 1].data, self.fields[table.section - 1]
        at = table.value
        states, tries = [], []
        for i in range(dword(data, at + 4)):
            entry = fields[at + 8].value + 8 * i
            states.append((dword(data, entry), fields.get(entry + 4)))
        for i in range(dword(data, at + 12)):
            entry = fields[at + 16].value + 20 * i
            catches = []
            for j in range(dword(data, entry + 12)):
                catch = fields[entry + 16].value + 16 * j
                catches.append((dword(data, catch), fields.get(catch + 4), dword(data, catch + 8), fields[catch + 12]))
            tries.append((*struct.unpack_from("<3i", data, entry), catches))
        return states, tries

    def funclet(self, label: coff.Symbol, starts: list[int]) -> Ours:
        """The code from the label to the next of `starts`: other labels are branches inside a funclet."""
        section = self.object.sections[label.section - 1]
        end = min((start for start in starts if start > label.value), default=section.size)
        return Ours(label, section.data[label.value:end], [
            Fixup(fixup.offset - label.value, fixup.kind, fixup.symbol, dword(section.data, fixup.offset))
            for fixup in section.relocations if label.value <= fixup.offset < end])


def retail_functions(raw: coff.Coff, sizes: dict[int, int], base: int) -> dict[int, Theirs]:
    result = {}
    for number, section in enumerate(raw.sections, 1):
        if not section.code:
            continue
        fixups = sorted(section.relocations, key=lambda fixup: fixup.offset)
        for symbol in raw.defined(number):
            rva = int(symbol.name.removeprefix("fn_"), 16) - base
            start, end, found = symbol.value, symbol.value + sizes[rva], []
            for fixup in fixups:
                if start <= fixup.offset < end:
                    name, addend = fixup.symbol.name, dword(section.data, fixup.offset)
                    place = int(name.rpartition("_")[2], 16) - base + addend
                    found.append((fixup.offset - start, fixup.kind, place, (name, addend)))
            result[rva] = Theirs(rva, section.data[start:end], found)
    return result


class Comparison:
    def __init__(self, base: coff.Coff, theirs: dict[int, Theirs], names: model.Names, image: Pe,
                 funclets: dict[int, int], stubs: dict[int, int], initializers: dict[str, int] | None = None):
        self.ours, self.theirs, self.names, self.image = Ourselves(base), theirs, names, image
        self.funclets, self.stubs = funclets, stubs     # funclet -> size, function -> its stub
        # These numbers change with every declaration in front, and the table of the names may be older than the object. So the
        # place of an initializer among those of the unit decides, then what refers to a function, and last its name.
        self.learned: dict[str, int] = dict(initializers or {})     # private name -> RVA
        self.numbers = False                            # whether the names of NUMBERED count already
        self.constants: dict[int, tuple[str, int]] = {}      # RVA -> our name for it, addend
        self.findings: list[tuple[str, str, str]] = []
        self.pairs: dict[int, Ours] = {}                # RVA -> our function
        self.handlers: set[int] = set()                 # functions whose exception records are equal
        for self.numbers in (False, True):
            self.pair()
            while self.learn():
                self.pair()
        self.read_constants()

    def address(self, symbol: coff.Symbol) -> int | None:
        """Where the executable has what this symbol of our object names."""
        rva = self.learned.get(symbol.name)
        if rva is None:
            rva = self.names.address(symbol.name)
            if rva is not None and NUMBERED.match(symbol.name) and (not self.numbers or rva in self.learned.values()):
                return None
        if rva is None and symbol.name in self.ours.weak:
            rva = self.names.address(self.ours.weak[symbol.name].name)
        return rva

    def pair(self) -> None:
        for ours in self.ours.functions:
            rva = self.address(ours.symbol)
            if rva in self.theirs:
                self.pairs.setdefault(rva, ours)

    def aligned(self):
        """(our fixup, RVA of its symbol) of every pair of functions with relocations at the same offsets."""
        for rva, ours in self.pairs.items():
            theirs = self.theirs[rva]
            if [fixup[:2] for fixup in ours.fixups] == [fixup[:2] for fixup in theirs.fixups]:
                for mine, (_, _, place, _) in zip(ours.fixups, theirs.fixups):
                    yield mine, place - mine.addend

    def learn(self) -> bool:
        places, users = defaultdict(set), defaultdict(set)
        for fixup, rva in self.aligned():
            symbol = fixup.symbol
            if PRIVATE.search(symbol.name) and symbol.storage != coff.LABEL:
                places[symbol.name].add(rva)
                users[rva].add(symbol.name)
        sections = {symbol.name: symbol for symbol in self.ours.object.symbols if symbol.section > 0}
        fresh = {}
        for name, found in places.items():
            rva = min(found)
            if len(found) > 1 or len(users[rva]) > 1 or name in self.learned or \
                    self.names.address(name) is not None and (self.numbers or not NUMBERED.match(name)):
                continue
            symbol = sections.get(name)
            if symbol is not None and symbol.type != coff.FUNCTION_TYPE:
                content = self.ours.content(symbol)
                if content is not None and content != self.image.read(rva, len(content)):
                    continue
            fresh[name] = rva
        self.learned |= fresh
        return bool(fresh)

    def read_constants(self) -> None:
        """Strings and real numbers: the address in the executable that holds the same bytes."""
        wanted = {}
        for ours in self.pairs.values():
            for fixup in ours.fixups:
                if LITERAL.match(fixup.symbol.name) and self.address(fixup.symbol) is None:
                    content = self.ours.content(fixup.symbol)
                    if content is not None and any(content):
                        wanted[fixup.symbol.name, fixup.addend] = content
        found = defaultdict(set)
        for theirs in self.theirs.values():
            for _, kind, rva, _ in theirs.fixups:
                if kind != coff.DIR32 or self.image.in_text(rva) or self.names.main(rva):
                    continue
                for (name, addend), content in wanted.items():
                    section = self.image.section_at(rva - addend)
                    if section and rva - addend + len(content) <= section.end \
                            and self.image.read(rva - addend, len(content)) == content:
                        found[name].add(rva - addend)
                        self.constants[rva] = (name, addend)
        for name, places in found.items():
            if len(places) > 1:         # the linker keeps one copy of a constant
                self.findings.append(("constant", "-", f"{name} is at {len(places)} addresses: "
                                      + ", ".join(f"{rva + self.image.base:#x}" for rva in sorted(places))))
                self.constants = {rva: place for rva, place in self.constants.items() if place[0] != name}

    def same_code(self, ours: Ours, rva: int, size: int) -> str | None:
        """What differs between a funclet of ours and one of the executable."""
        if len(ours.data) != size:
            return f"funclet {rva + self.image.base:#x} has {size:#x} bytes, ours {len(ours.data):#x}"
        mine, retail = bytearray(ours.data), bytearray(self.image.read(rva, size))
        for offset, kind, symbol, addend in ours.fixups:
            place = dword(retail, offset) + (rva + offset + 4 if kind == coff.REL32 else -self.image.base)
            address = self.address(symbol)
            if address is None or address + addend != place:
                return (f"funclet {rva + self.image.base:#x} refers to {self.display(place)}, "
                        f"ours to {symbol.name}" + (NAMELESS if address is None else ""))
            mine[offset:offset + 4] = retail[offset:offset + 4] = bytes(4)
        return None if mine == retail else f"funclet {rva + self.image.base:#x} has other instructions"

    def other_handler(self, ours: Ours, rva: int, label: coff.Symbol) -> str | None:
        """What differs between the exception records of the pair at `rva`."""
        if rva not in self.stubs:
            return "the executable has no handler for it"
        record = self.ours.handler(label)
        if record is None:
            return f"{label.name} is no C++ handler"
        states, tries = record
        info = self.image.dword(self.stubs[rva] + 1) - self.image.base
        retail_states, retail_tries, _ = eh.record(self.image, info)
        if [(following, bool(funclet)) for following, funclet in states] \
                != [(following, bool(funclet)) for following, funclet in retail_states]:
            return f"its unwind map has {len(retail_states)} states, ours {len(states)}, or they are chained otherwise"
        shape, retail_shape = ([(*limits, [(flags, displacement) for flags, _, displacement, _ in catches])
                                for *limits, catches in blocks] for blocks in (tries, retail_tries))
        if shape != retail_shape:
            return "its try blocks have other states or catch parameters"
        for (*_, catches), (*_, retail_catches) in zip(tries, retail_tries):
            for (_, kind, _, block), (_, retail_kind, _, retail_block) in zip(catches, retail_catches):
                place = retail_kind - self.image.base if retail_kind else None
                if (self.address(kind) if kind else None) != place:
                    return f"a catch block takes {self.display(place) if place else '...'}, ours {kind and kind.name}"
                if len(ours.data) == len(self.theirs[rva].data) and block.value - ours.symbol.value != retail_block - rva:
                    return f"a catch block starts at +{retail_block - rva:#x}, ours at +{block.value:#x}"
        starts = [label.value, *(funclet.value for _, funclet in states if funclet is not None)]
        for (_, mine), (_, place) in zip(states, retail_states):
            if mine is not None:
                if problem := self.same_code(self.ours.funclet(mine, starts), place, self.funclets[place]):
                    return problem
        return None

    def display(self, rva: int) -> str:
        return self.names.main(rva) or f"{rva + self.image.base:#x}"

    def title(self, rva: int) -> str:
        return self.names.main(rva) or f"fn_{rva + self.image.base:x}"

    def our_place(self, rva: int, ours: Ours, fixup: Fixup) -> tuple[str, int]:
        symbol = fixup.symbol
        if symbol.section == ours.symbol.section:           # a switch table or a catch block of its own
            return self.title(rva), symbol.value - ours.symbol.value + fixup.addend
        if symbol.section > 0 and self.ours.object.sections[symbol.section - 1].name == ".text$x":
            if problem := self.other_handler(ours, rva, symbol):
                self.findings.append(("handler", self.title(rva), problem))
            else:
                self.handlers.add(rva)
            return f"__ehhandler${self.title(rva)}", fixup.addend
        address = self.address(symbol)
        if address is None:
            return symbol.name, fixup.addend
        if name := self.names.main(address + fixup.addend):
            return name, 0
        return self.constants.setdefault(address + fixup.addend, (symbol.name, fixup.addend))

    def their_place(self, theirs: Theirs, rva: int, raw: tuple[str, int]) -> tuple[str, int]:
        if theirs.rva <= rva < theirs.rva + len(theirs.data):
            return self.title(theirs.rva), rva - theirs.rva
        if theirs.rva in self.handlers and rva == self.stubs[theirs.rva]:
            return f"__ehhandler${self.title(theirs.rva)}", 0
        if name := self.names.main(rva):
            return name, 0
        return self.constants.get(rva, raw)

    def is_false_fold(self, ours: Ours, rva: int) -> bool:
        """Whether the function at `rva` has another name and other instructions, whatever they refer to."""
        if model.plain(self.names.main(rva) or "") == model.plain(ours.symbol.name):
            return False
        mine, retail = bytearray(ours.data), bytearray(self.image.read(rva, len(ours.data)))
        for offset, *_ in ours.fixups:
            mine[offset:offset + 4] = retail[offset:offset + 4] = bytes(4)
        return mine != retail

    def objects(self) -> tuple[coff.Coff, coff.Coff]:
        """(base, target): what objdiff compares."""
        base, target = Writer(), Writer()
        for rva, ours in sorted(self.pairs.items()):
            base.add(self.title(rva), ours.data,
                     [(fixup.offset, fixup.kind, *self.our_place(rva, ours, fixup)) for fixup in ours.fixups])
        for rva, theirs in sorted(self.theirs.items()):
            target.add(self.title(rva), theirs.data,
                       [(offset, kind, *self.their_place(theirs, place, raw)) for offset, kind, place, raw in theirs.fixups])
        return base.object, target.object

    def exact(self) -> dict[int, bool]:
        """The functions of the unit in the executable, and whether ours is the same: what objdiff gives 100."""
        def bodies(side: coff.Coff) -> dict[str, tuple]:
            return {symbol.name: (section.data, [(fixup.offset, fixup.kind, fixup.symbol.name) for fixup in section.relocations])
                    for symbol in side.symbols if symbol.section > 0 and (section := side.sections[symbol.section - 1])}

        ours, theirs = map(bodies, self.objects())
        return {rva: ours.get(name) == theirs[name] for rva in self.theirs for name in [self.title(rva)]}

    def inventory(self) -> None:
        """Findings: names without an address, functions that only one side has."""
        proposals = defaultdict(lambda: defaultdict(int))
        for fixup, rva in self.aligned():
            if self.address(fixup.symbol) is None and fixup.symbol.storage != coff.LABEL:
                proposals[fixup.symbol.name][rva] += 1
        for ours in self.pairs.values():
            for fixup in ours.fixups:
                if self.address(fixup.symbol) is None and fixup.symbol.section != ours.symbol.section \
                        and fixup.symbol.storage != coff.LABEL:
                    proposals[fixup.symbol.name]
        constants = {name for name, _ in self.constants.values()}
        for name, places in sorted(proposals.items()):
            if name in constants:
                continue
            text = ", ".join(f"{self.display(rva)} ({count} uses)" for rva, count in
                             sorted(places.items(), key=lambda item: -item[1]))
            self.findings.append(("unnamed", "-", f"{name} has no address" + (f"; it may be {text}" if text else "")))
        for rva, theirs in sorted(self.theirs.items()):
            if rva not in self.pairs:
                self.findings.append(("missing", self.title(rva), f"{rva + self.image.base:#x}, "
                                      f"{len(theirs.data):#x} bytes: our object has no such function"))
        paired = {id(ours) for ours in self.pairs.values()}
        for ours in self.ours.functions:
            if id(ours) not in paired:
                rva = self.address(ours.symbol)
                if rva is not None and self.is_false_fold(ours, rva):
                    self.findings.append(("fold", ours.symbol.name, "config/retail/folds.tsv sends it to "
                                          f"{self.display(rva)}, but our body has other instructions"))
                self.findings.append(("extra", ours.symbol.name, "no address is known for it" if rva is None else
                                      f"{rva + self.image.base:#x} belongs to {tables.unit_of(rva)}"))


class Writer:
    """An object with one section for each function. References are undefined symbols of
    their own: objdiff takes two defined symbols at equal offsets for the same one."""

    def __init__(self):
        self.object, self.references = coff.Coff(), {}

    def add(self, name: str, data: bytes, fixups: list[tuple[int, int, str, int]]) -> None:
        data, relocations = bytearray(data), []
        for offset, kind, symbol, addend in fixups:
            if symbol not in self.references:
                self.references[symbol] = coff.Symbol(symbol, 0, 0, 0, coff.EXTERNAL)
                self.object.symbols.append(self.references[symbol])
            struct.pack_into("<i", data, offset, addend)
            relocations.append(coff.Relocation(offset, self.references[symbol], kind))
        self.object.sections.append(coff.Section(".text", 0x60500020, bytes(data), len(data), relocations))
        self.object.symbols.append(coff.Symbol(name, 0, len(self.object.sections), coff.FUNCTION_TYPE, coff.EXTERNAL))


def of(unit: str, image: Pe, ours: coff.Coff | None = None) -> Comparison:
    """The comparison of a unit whose two objects are up to date, or of another object in place of ours."""
    funclets, stubs = {}, {}
    for row in tsv.read(FUNCLETS):
        if row["state"] == "-1":
            stubs[int(row["owner"], 16)] = int(row["rva"], 16)
        else:
            funclets[int(row["rva"], 16)] = int(row["size"], 16)
    sizes = {function.rva: function.size for function in tables.functions()}
    theirs = retail_functions(coff.Coff.read(RAW / f"{unit}.obj"), sizes, image.base)
    ours = ours or coff.Coff.read(BASE / f"{unit}.obj")
    initializers = {symbol.name: rva for symbol, rva in claims.initializer_pairs(unit, ours, image)[0]}
    return Comparison(ours, theirs, model.Names(unit, image), image, funclets, stubs, initializers)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 normalize", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit")
    unit = parser.parse_args(argv).unit
    comparison = of(unit, Pe(VIEW))
    for side, object_ in zip(("base", "target"), comparison.objects()):
        tsv.write_if_changed(NORMALIZED / side / f"{unit}.obj", object_.write())
    comparison.inventory()
    tsv.write(FINDINGS / f"{unit}.tsv", ["kind", "function", "text"], comparison.findings)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
