"""homm4 debug-map - the linker map of our debug build against the one of October 2002: a second target, although it is no executable.

    homm4 debug-map            one line for each unit that differs, then the sums
    homm4 debug-map UNIT...    everything that differs, with both sides and the likely place in our source; compiles the debug
                               objects of these units first
    homm4 debug-map --text T   whether 2002 has the text T in an inline function: the names of texts keep 32 characters, but also the
                               length and a checksum of the whole, which proves the rest of a guess
    homm4 debug-map --numbers UNIT...
                               which headers stood in front of which, by the numbers of the initializers (debug_numbers.py)
    homm4 debug-map --open [UNIT...]
                               the functions that 2002 has in another form, and what was tried with each (open_forms.py);
                               --write-readme writes the same as docs/todos/debug-forms.md, --versions the table of what Complete
                               has with the code of the two older programs
    homm4 debug-map --renew    in the checkout with the main branch, after a merge: compile every debug object that is out of date

    symbols/heroes4_debug.map --> config/symbols/shapes.tsv, places.tsv --+
                                                                          +--> what 2002 has and we do not, and the reverse
    `homm4 link --debug` -------> build/link/debug.map, the objects ------+      debug_link.py says whose objects it takes

A debug build expands nothing, so every inline function that a source uses stands in the map with its name, under the first object of
the link that needs it, and in the order of the first use:

    source                              object
    void f() { a(); b(); }              f  g        the functions of the source in their order
    void g() { b(); c(); }              a  b  c     then the inline ones: c missing, or behind b, says where to look: in g

    cause         meaning
    spelling      the same function with another access, `class` for `struct`, another constness, static or not, or in an unnamed
                  namespace: this makes no code, and 2002 proves the spelling
    types         other parameters or another result: a mistake of ours, or a change of Complete
    inline        inline there and ordinary with us, or the reverse. Often without a difference in the code: the place in Complete says
                  whether it still is. A copy of an inline function stands in the first object that calls it, behind its first user
    name          the same code at the same place under another name: the name of 2002 is the original one
    missing       no object of ours has it: a lost helper, one in our headers that nobody calls, or one that Complete dropped
    use           we have it, but only 2002 needs it in this unit: a lost call
    too early     we need it here, and 2002 first in a later unit: a call that the original did not have
    callee        a function with the length and the calls of 2002 calls one that 2002 has nowhere: we have the wrong type or the wrong
                  name there. Where the code is the same for two types, as for t_counted_ptr<t_adventure_object> and one of a class
                  derived from it, nothing but this and `use` shows it
    extra         2002 has no such function: new in Complete, or ours alone
    calls, size   the same function with other calls, or only with another length: `homm4 sema shape UNIT` shows where
    order         both need it first in this unit, but it is defined at another place: of what a function needs, the compiler takes the
                  definition that comes first in the text. For a member of a class template that is the place where the class is
                  completed first, so it tells the order of members and includes
    initializers  another number of `_$E` than Complete has: other variables with constructors, or other headers
    variable      a variable of 2002 that we lack or name otherwise, one of ours that 2002 lacks, or another section
    table         a virtual table with more or fewer entries than Complete's, or one that Complete lacks
    string        a text of an inline function, most often of an assert: only one side has it, or it has another first unit although the
                  function has not, so that this function has another text there, or another function has this one
    constant      a real number that no source of 2002 had at this place of the link, or one of 2002 that ours lacks there. The release
                  hides it: `/ 200.0f` is a product with 0.005f. With each number stand the forms that 2002 can have had (debug_constants.py)
    unnamed       the length of the statics and texts without a name between two names

The debug build is two months older than Complete. A difference is a mistake of ours only where the code of Complete does not
contradict it: `exact` says that our function gives Complete's code already, and what Complete's tables and initializers confirm is
only counted. Where somebody has read Complete and found that it changed the thing, config/reviews/debug_map.tsv has a row with the
reason (cause, then patterns for the unit and the name of 2002): these are only counted too, and `homm4 model` does not report the name.
config/reviews/absent.tsv does the same for the functions that we lack; those with the verdict `open` are still shown.
A row that covers nothing any more is called spent. It links again only when one of the objects is another one than in the last link.
"""
from __future__ import annotations

import argparse
import re
from bisect import bisect_left
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field
from difflib import SequenceMatcher
from fnmatch import filter as matching
from functools import cache, reduce
from operator import xor
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import build, configure, debug_constants, debug_link, debug_numbers, open_forms
from homm4.build.debug_link import MAP
from homm4.census import older
from homm4.compare import order
from homm4.compile import cc
from homm4.core import coff, hold, linker_map, tables, tsv
from homm4.core.project import ROOT, sources
from homm4.core.tables import Place, Shape

CAUSES = ("spelling", "types", "inline", "name", "missing", "use", "too early", "callee", "extra", "calls", "size", "order",
          "initializers", "variable", "table", "string", "constant", "unnamed")
QUALIFIED = re.compile(r"(?:\?\?_?[0-9A-Z]|\?).*?@@")
UNNAMED = re.compile(r"\?%c:\\[^@]*@")
STRING = re.compile(r"\?\?_C@_0(([A-P]+@|[0-9])(?:[A-P]*@|[0-9]))(.*)$")
#: The checksum in the name of a literal: what each bit of the sum so far, and each bit of the next character, add to the next sum.
#: Read off from 1,840 literals in a source of our own, and right for all others that we tried.
STEP = (0x9700, 0xb900, 0x7200, 0x7300, 0xe600, 0xcc00, 0x0f00, 0x1e00, 0xab01, 0x5602, 0xac04, 0x5808, 0xb010, 0xf720, 0xee40, 0x4b80)
NEXT = (0xaa97, 0x552e, 0xaa5c, 0x54b8, 0xa970, 0x52e0, 0xa5c0, 0x4b80)
#: What the compiler numbers anew in each unit.
NUMBER = re.compile(r"(?<=\$S)\d+(?=@)")
#: Free templates: their names hold no arguments, so two of them are no pair.
LIBRARY = re.compile(r"\?\w+@std@@Y")
FREE = re.compile(r"\?(\?\w)?\w*@(\?%[^@]*@)?@Y")
#: `@@`, then the access and the constness of a member: in front of it stands its class.
MEMBER = re.compile(r"@@(?=[AIQEMU][AB]E)")
INITIALIZER = re.compile(r"_\$E\d+$")
#: The folder of the game in a literal; 2002 has it in small letters.
HEADERS = re.compile(r"C:\\Work\\game\\", re.I)
ACCESS = {"A": "private", "E": "private virtual", "C": "private static", "I": "protected", "M": "protected virtual",
          "K": "protected static", "Q": "public", "U": "public virtual", "S": "public static"}


class Finding(NamedTuple):
    cause: str
    unit: str
    name: str
    text: str


@dataclass(slots=True)
class Object:
    """What one of our debug objects says that the map does not."""
    order: list[str] = field(default_factory=list)              # its functions
    root: dict[str, str] = field(default_factory=dict)          # inline function -> the function of the source that leads to it first
    user: dict[str, str] = field(default_factory=dict)          # function -> the first one that needs it
    calls: dict[str, set[str]] = field(default_factory=lambda: defaultdict(set))    # function -> those that call it
    texts: dict[str, str] = field(default_factory=dict)         # name of a literal -> its text
    entries: list[str] = field(default_factory=list)            # the initializers that .CRT$XCU lists
    tables: dict[str, int] = field(default_factory=dict)        # virtual table -> its entries
    needs: dict[str, list[str]] = field(default_factory=lambda: defaultdict(list))  # name of a real number or a literal -> its functions


def plain(name: str) -> str:
    return NUMBER.sub("", model.plain(name))


def number(code: str) -> int:
    """A length as decorated names write it: `5` is 6, `BK@` is 26."""
    if code.isdigit():
        return int(code) + 1
    return int("".join(f"{ord(letter) - 65:x}" for letter in code.rstrip("@")), 16)


def literal(name: str) -> tuple[int, str] | None:
    """(length, the characters that the name keeps) of a literal of the map of 2002."""
    if (match := STRING.match(name)) is None:
        return None
    body = re.sub(r"\?\$([A-P])([A-P])", lambda m: chr((ord(m[1]) - 65) * 16 + ord(m[2]) - 65), match[3].removesuffix("@"))
    return number(match[2]), re.sub(r"\?(\d)", lambda m: ",/\\:. \n\t'-"[int(m[1])], body).lower()


def as_there(text: str) -> tuple[int, str]:
    """The same for one of our literals, with the path that the original header had."""
    text = HEADERS.sub(lambda _: "C:\\work\\game\\", text)
    return len(text), text[:32].lower()


def code(value: int) -> str:
    """A number as decorated names write it, the reverse of number()."""
    if 1 <= value <= 10:
        return str(value - 1)
    return (f"{value:x}" if value else "").translate({ord(c): 65 + int(c, 16) for c in "0123456789abcdef"}) + "@"


def sums(text: str) -> str:
    """Length and checksum of a whole text, as they stand in its name `??_C@_0BP@NJKI@g_factory_...`: BP@NJKI@. The name itself
    keeps only 32 characters, so this is how the rest of an assert is proven."""
    value = 0
    for character in text.encode("latin-1"):
        bits = [STEP[i] for i in range(16) if value >> i & 1] + [NEXT[i] for i in range(8) if character >> i & 1]
        value = reduce(xor, bits, 0)
    return code(len(text) + 1) + code(value)


def ways(text: str) -> set[str]:
    """The ways in which the original sources put blanks into one expression: `f(x)` or `f( x )`, `a[i]`, `cast<t>(x)`, `t const *`."""
    found = {text}
    for before, behind in (r"\((?=[^\s)])", r"(?<=[^\s(])\)"), (r"\[(?=\S)", r"(?<=\S)\]"), (r"(?<=_cast)<(?=\S)", r"(?<=\S)>(?=\s*\()"):
        found |= {re.sub(behind, lambda m: " " + m[0], re.sub(before, lambda m: m[0] + " ", way)) for way in found}
    return found | {re.sub(r"(\w)([*&])", r"\1 \2", way) for way in found}


def read_object(path: Path) -> Object:
    object_, found = coff.Coff.read(path), Object()
    functions = {symbol for symbol in object_.symbols if symbol.type == coff.FUNCTION_TYPE and symbol.section > 0}
    inline = {symbol.section for symbol in object_.symbols if symbol.section > 0 and symbol.storage == coff.STATIC and symbol.aux
              and symbol.name == object_.sections[symbol.section - 1].name and symbol.aux[14] == 2}
    spans = []
    for at, section in enumerate(object_.sections, 1):
        if section.name == ".text":
            own = [symbol for symbol in object_.defined(at) if symbol in functions]
            spans += [(symbol, end, section) for symbol, end in zip(own, [*(s.value for s in own[1:]), section.size])]
    tables_ = {symbol.section: symbol for symbol in object_.symbols if symbol.section > 0 and symbol.name.startswith("??_7")}
    for symbol, end, section in spans:
        name = plain(symbol.name)
        found.order.append(name)
        for fixup in section.relocations:
            if symbol.value <= fixup.offset < end:
                if fixup.symbol.type == coff.FUNCTION_TYPE:
                    found.calls[plain(fixup.symbol.name)].add(name)
                if fixup.symbol.name.startswith(("__real@", "??_C@")) and name not in found.needs[fixup.symbol.name]:
                    found.needs[fixup.symbol.name].append(name)
                needed = [fixup.symbol]
                if fixup.symbol.section in tables_:
                    needed = [entry.symbol for entry in object_.sections[fixup.symbol.section - 1].relocations]
                for other in needed:
                    if other.type == coff.FUNCTION_TYPE and other is not symbol:
                        found.user.setdefault(plain(other.name), name)
    kinds = {plain(symbol.name): symbol.section in inline for symbol, _, _ in spans}
    for name in found.order:
        at, seen = name, set()
        while kinds.get(at) and at not in seen and at in found.user:
            seen.add(at)
            at = found.user[at]
        found.root[name] = at
    for section, symbol in tables_.items():
        fixups = object_.sections[section - 1].relocations
        found.tables[plain(symbol.name)] = sum(fixup.offset >= symbol.value for fixup in fixups)
    found.entries = [fixup.symbol.name for section in object_.sections if section.name == ".CRT$XCU" for fixup in section.relocations]
    for symbol in object_.symbols:
        if symbol.section > 0 and symbol.name.startswith("??_C@_0") and object_.sections[symbol.section - 1].data:
            found.texts[symbol.name] = object_.sections[symbol.section - 1].data[symbol.value:].decode("latin-1")
    return found


@cache
def objects() -> dict[str, Object]:
    paths = {choice.unit: Path(choice.path) for choice in debug_link.linked()}
    with ProcessPoolExecutor(8) as pool:
        return dict(zip(paths, pool.map(read_object, paths.values(), chunksize=8)))


def shapes(text: str) -> list[Shape]:
    """The game's functions of our map, as tables.shapes gives those of 2002."""
    fixups = linker_map.relative_fixups(text)
    found = [symbol for symbol in linker_map.symbols(text) if symbol.section == ".text"]
    places = {(symbol.rva, symbol.name) for symbol in found}
    # The second name of a deleting destructor, which no object defines: see model.destructor.
    found = [symbol for symbol in found if not (symbol.name.startswith("??_E") and (symbol.rva, "??_G" + symbol.name[4:]) in places)]
    end, start = linker_map.lengths(text)[".text"], found[0].rva
    ours = []
    for symbol, after in zip(found, [*found[1:], None]):
        if symbol.library not in ("-", "zlib"):
            continue
        room = (after.rva if after else start + end) - symbol.rva
        last = symbol.inline or after is None or after.inline or after.object != symbol.object
        kind = "inline" if symbol.inline else "init" if INITIALIZER.match(symbol.name) else "static" if symbol.static else "ordinary"
        calls = fixups[bisect_left(fixups, symbol.rva):bisect_left(fixups, symbol.rva + room)]
        ours.append(Shape(symbol.object, kind, range(room - 15 if last else room, room + 1), symbol.name,
                          tuple(at - symbol.rva for at in calls)))
    return ours


def same_size(there: Shape, here: Shape) -> bool:
    return max(there.sizes[0], here.sizes[0]) <= min(there.sizes[-1], here.sizes[-1])


def qualified(name: str) -> str:
    return match[0] if (match := QUALIFIED.match(name)) else name


def alike(there: str, here: str) -> float:
    return SequenceMatcher(None, there, here, autojunk=False).ratio()


def is_overload(there: str, here: str) -> bool:
    """Two functions of a library, or two constructors or operators of one template: another call, not another declaration."""
    classes = [MEMBER.split(name, 1)[0] for name in (there, here)]
    return bool(LIBRARY.match(there) or classes[0].endswith("@std") or re.match(r"\?\?\w\?\$", there) and classes[0] == classes[1])


def spelling(there: str, here: str) -> str | None:
    """How two decorated names of one function differ, if the difference makes no code."""
    there, here = there[len(qualified(there)):], here[len(qualified(here)):]
    if there[1:] == here[1:] and there[:1] in ACCESS and here[:1] in ACCESS:
        return f"{ACCESS[there[0]]}, ours {ACCESS[here[0]]}"
    if there[:1] in ACCESS and there[1:2] + here[1:2] in ("AB", "BA") and there[2:] == here[2:]:
        return ("const" if there[1] == "B" else "not const") + (f" and {ACCESS[there[0]]}" if there[0] != here[0] else "") + " there"
    if UNNAMED.sub("", there) == UNNAMED.sub("", here):
        return "a type of it stands in the unnamed namespace " + ("there only" if len(there) > len(here) else "with us only")
    records = [re.sub(r"[VU](?=\w*[a-z])", "V", name) for name in (there, here)]
    if records[0] == records[1]:
        return "`class` for `struct` or the reverse"
    layers = [re.sub(r"(?<=[AP])[AB](?=[VUWPDEFGHIJKMN_])", "A", name) for name in (there, here)]
    if layers[0] == layers[1]:
        return "another const"
    return None


def kind(name: str) -> str:
    """variable, table, string; nothing for a table of the library and for what the compiler adds."""
    if name.startswith("??_7"):
        return "" if "@std@@6B" in name else "table"
    if name.startswith("??_C@"):
        return "string"
    return "" if name[:2] in ("??", "__") else "variable"


class Maps:
    def __init__(self):
        text = MAP.read_text("latin-1")
        self.units = [unit for unit, library, _ in tables.debug_units()]
        known = set(self.units)
        self.new = {unit for unit in sources() if unit not in known}
        self.there = [shape for shape in tables.shapes() if shape.unit in known]
        self.here = shapes(text)
        self.places = [place for place in tables.places() if place.unit in known]
        self.our_places = [Place(symbol.object, symbol.section, symbol.offset, size, symbol.name)
                           for symbol, size in linker_map.data(text) if symbol.library in ("-", "zlib") and symbol.object != "<common>"]
        self.exact = {plain(row["fn"]) for row in tsv.read(ROOT / "config/match_baseline.tsv") if row["max_fuzzy"] == "100.0000"}
        self.complete = {plain(row["name"]): int(row["rva"], 16) for file in ("functions.tsv", "data.tsv")
                         for row in tsv.read(tables.SYMBOLS / file)}
        self.image = order.retail().image
        self.rank = {unit: at for at, unit in enumerate([*self.units, *sorted(self.new)])}
        self.total: Counter = Counter()
        self.found: list[Finding] = []
        self.swaps: Counter = Counter()
        self.spent: list[tables.Change] = []

    def add(self, cause: str, unit: str, name: str, text: str) -> None:
        self.found.append(Finding(cause, unit, name, text))

    def score(self, name: str) -> str:
        return ", exact" if name in self.exact else ""

    def functions(self) -> None:
        def key(shape: Shape):
            name = plain(shape.name)
            return (shape.unit, name) if shape.kind == "static" else name

        there = {key(shape): shape for shape in self.there if shape.kind != "init"}
        here = {key(shape): shape for shape in self.here if shape.kind != "init"}
        by_name = defaultdict(list)
        for shape in here.values():
            by_name[qualified(plain(shape.name))].append(shape)
        left = {k: shape for k, shape in here.items() if k not in there}
        # read(stream, t_skill&) and read(stream, t_hero&): where one overload of a free function agrees, two others are no pair.
        overloads = {qualified(plain(shape.name)) for k, shape in there.items() if k in here and FREE.match(shape.name)}
        lost = []
        for k, shape in there.items():
            ours = here.get(k)
            if ours is None:
                lost.append(shape)
                continue
            self.total["functions that agree" if (same := same_size(shape, ours)) and shape.calls == ours.calls
                       else "with other calls" if len(shape.calls) != len(ours.calls) else "with another length only"] += 1
            if not same or shape.calls != ours.calls:
                self.add("calls" if len(shape.calls) != len(ours.calls) else "size", shape.unit, plain(shape.name),
                         f"{shape.sizes[-1]:#x} bytes and {len(shape.calls)} calls there, {ours.sizes[-1]:#x} and {len(ours.calls)} with us"
                         + self.score(plain(shape.name)))
            if (shape.kind == "inline") != (ours.kind == "inline"):
                name = plain(shape.name)
                at = f"; Complete has it at {self.image.base + self.complete[name]:#x}" if name in self.complete else ""
                self.add("inline", shape.unit, name, f"{shape.kind} there, with us {ours.kind} and first in {ours.unit}{at}{self.score(name)}")
            elif shape.unit != ours.unit and shape.kind == "inline":
                self.other_unit(shape, ours)
        names = self.renamed(lost, left)
        for shape in lost:
            name = plain(shape.name)
            twins = [ours for ours in by_name[qualified(name)] if key(ours) in left and not is_overload(name, plain(ours.name))
                     and (qualified(name) not in overloads or spelling(name, plain(ours.name)))]
            twin = min(twins, key=lambda ours: (spelling(name, plain(ours.name)) is None, -alike(name, plain(ours.name)), ours.name), default=None)
            k = names.get(key(shape))
            if k in left and qualified(plain(here[k].name)) == qualified(name) and not LIBRARY.match(name):
                twin = here[k]              # the same name at the same place
            said = twin and (f"{shape.kind}, ours {twin.kind}" if name == plain(twin.name) else spelling(name, plain(twin.name)))
            if twin and (said or k not in left or twin is here[k]):
                left.pop(key(twin))
                self.add("spelling" if said else "types", shape.unit, name, (said or f"ours: {plain(twin.name)}") + self.score(plain(twin.name)))
            elif k in left:
                left.pop(k)
                ours = plain(here[k].name)
                self.add("name", shape.unit, name, f"ours: {ours}{self.score(ours)}")
            else:
                self.add("missing", shape.unit, name, self.where(shape))
        same = {k for k, shape in there.items() if k in here and same_size(shape, here[k]) and shape.calls == here[k].calls}
        for shape in left.values():
            if user := self.unchanged_user(plain(shape.name), same):
                self.add("callee", user[0], plain(shape.name), f"called by {user[1]}, which has the shape of 2002{self.score(user[1])}")
            elif shape.unit in self.new:
                self.total["extra in units that 2002 lacks"] += 1
            else:
                user = objects()[shape.unit].user.get(plain(shape.name)) if shape.unit in objects() else None
                self.add("extra", shape.unit, plain(shape.name), (f"needed by {user}" if user else "") + self.score(plain(shape.name)))

    def unchanged_user(self, name: str, same: set) -> tuple[str, str] | None:
        """(unit, function) of the first caller that has the length and the calls of 2002; a static function counts for its unit only."""
        return next(((unit, user) for unit, object_ in objects().items() for user in sorted(object_.calls.get(name, ()))
                     if (user in same or (unit, user) in same) and unit not in self.new), None)

    def renamed(self, lost: list[Shape], left: dict) -> dict:
        """key there -> key here, where equal code stands between equal neighbours."""
        found, wanted = {}, {(shape.unit, plain(shape.name)) for shape in lost}
        free = {(shape.unit, plain(shape.name)): k for k, shape in left.items()}
        sides = (defaultdict(list), defaultdict(list))
        for side, listed in zip(sides, (self.there, self.here)):
            for shape in listed:
                side[shape.unit].append(shape)
        for unit, a in sides[0].items():
            b = sides[1].get(unit, [])
            blocks = SequenceMatcher(None, [plain(s.name) for s in a], [plain(s.name) for s in b], autojunk=False).get_opcodes()
            for tag, a1, a2, b1, b2 in blocks:
                if tag != "replace":
                    continue
                left_a = [s for s in a[a1:a2] if (unit, plain(s.name)) in wanted]
                left_b = [s for s in b[b1:b2] if (unit, plain(s.name)) in free]
                equal = [same_size(x, y) and x.calls == y.calls for x, y in zip(left_a, left_b)]
                for x, y, good in zip(left_a, left_b, equal):
                    if good and len(left_a) == len(left_b) and (all(equal) or len(x.calls) > 1):
                        name = plain(x.name)
                        found[(unit, name) if x.kind == "static" else name] = free[unit, plain(y.name)]
                        self.swaps[swap(name, plain(y.name))] += 1
        # A type with another name: its other functions need no equal neighbours.
        types = [(there, here) for (there, here), count in self.swaps.items() if count > 2]
        for shape in lost:
            for there, here in types:
                name = plain(shape.name)
                other = name.replace(there + "@", here + "@")
                if shape.kind != "static" and name not in found and other != name and other in left:
                    found[name] = other
        return found

    def callers(self, unit: str, name: str) -> tuple[list[str], str]:
        """The functions of the unit that may hold the first use, and the neighbours that say so."""
        ours, inline = objects().get(unit), [plain(s.name) for s in self.by_unit[unit] if s.kind == "inline"]
        if ours is None or name not in inline:
            return [], ""
        at, place = inline.index(name), {other: i for i, other in enumerate(ours.order)}
        before = next((other for other in reversed(inline[:at]) if other in place), None)
        behind = next((other for other in inline[at + 1:] if other in place), None)
        ends = sorted(place[ours.root[other]] for other in (before, behind) if other and ours.root[other] in place)
        near = {ours.order[i] for i in range(ends[0], ends[-1] + 1)} if ends else set()
        near |= {other for other in inline[max(0, at - 12):at] if other in place}
        more = [other for other in ours.order if other in near and other in self.calls_here
                and len(self.calls_there.get(other, ())) > len(self.calls_here[other])]
        text = "; ".join(f"{word} {other}, which {ours.root[other]} needs first" for word, other in (("behind", before), ("in front of", behind)) if other)
        return more, text

    def where(self, shape: Shape) -> str:
        more, text = self.callers(shape.unit, plain(shape.name))
        calls = "; ".join(f"{name} has {len(self.calls_there[name])} calls there and {len(self.calls_here[name])} with us{self.score(name)}"
                          for name in more[:4])
        rva = self.complete.get(plain(shape.name))
        there = f"; Complete has it at {rva + 0x400000:#x}" if rva else ""
        return f"{shape.kind}, {shape.sizes[-1]:#x} bytes, {len(shape.calls)} calls{there}" + (f"; {calls}" if calls else "") + (f"; {text}" if text else "")

    def other_unit(self, there: Shape, here: Shape) -> None:
        name = plain(there.name)
        if self.rank.get(there.unit, 0) < self.rank.get(here.unit, 0):
            if there.unit in objects():
                self.add("use", there.unit, name, f"ours first in {here.unit}; {self.where(there)}")
        else:
            ours = objects().get(here.unit)
            user = ours.user.get(name, "a virtual table") if ours else "?"
            self.add("too early", here.unit, name, f"needed by {user}{self.score(user)}; in 2002 first in {there.unit}")

    def order(self) -> None:
        """The functions of a unit that leave the longest common order, those that moved together as one finding."""
        ours = defaultdict(list)
        for shape in self.here:
            if shape.kind != "init":
                ours[shape.unit].append(plain(shape.name))
        for unit in objects():
            here, place = ours[unit], {name: at for at, name in enumerate(ours[unit])}
            there = [plain(shape.name) for shape in self.by_unit[unit] if plain(shape.name) in place]
            kept = set(rising([place[name] for name in there]))
            self.total["functions in the order of 2002"] += len(kept)
            self.total["functions at another place of their unit"] += len(there) - len(kept)
            moved: list[list[int]] = []
            for at, name in enumerate(there):
                if at in kept:
                    continue
                if moved and moved[-1][-1] == at - 1 and place[there[at - 1]] < place[name]:
                    moved[-1].append(at)
                else:
                    moved.append([at])
            for first, *more in moved:
                name = there[first]
                before = there[first - 1] if first else "nothing"
                here_before = here[place[name] - 1] if place[name] else "nothing"
                self.add("order", unit, name, (f"and the {len(more)} behind it; " if more else "")
                         + f"there behind {before}, ours behind {here_before}")

    def initializers(self) -> None:
        """An entry of .CRT$XCU is one variable. The functions behind it look alike in all units, so ours tell which are entries in 2002."""
        entries, there = set(), Counter()
        for unit, object_ in objects().items():
            entries |= {(unit, name) for name in object_.entries}
        looks = {shape.calls for shape in self.here if (shape.unit, shape.name) in entries}
        for shape in self.there:
            there[shape.unit] += shape.kind == "init" and shape.calls in looks
        ours, complete = Counter(unit for unit, _ in entries), Counter(map(tables.unit_of, order.initializers(order.retail().image)))
        for unit in objects():
            agree = ours[unit] == complete[unit]
            self.total["units with the initializers of Complete" if agree else "with another number"] += 1
            if not agree:
                self.add("initializers", unit, "_$E", f"{there[unit]} in 2002, {complete[unit]} in Complete, {ours[unit]} with us")
            elif there[unit] != ours[unit]:
                self.total["of them with another number in 2002"] += 1

    def data(self) -> None:
        there, here = {plain(p.name): p for p in self.places}, {plain(p.name): p for p in self.our_places}

        classes = {name[:name.index("@@6B")] for name in here if name.startswith("??_7") and "@@6B" in name}

        for name, place in there.items():
            cause, ours = kind(name), here.get(name)
            if cause in ("", "string"):
                continue
            if cause == "table":
                self.table(name, place, name in here or name[:name.index("@@6B")] in classes)
            elif ours is None:
                twin = next((p for n, p in here.items() if n not in there and p.unit == place.unit and p.section == place.section
                             and p.size == place.size and kind(n) == cause and self.beside(name, n, there, here)), None)
                self.total["variables that we lack"] += 1
                self.add(cause, place.unit, name, f"{place.section}, up to {place.size:#x} bytes"
                         + (f"; ours at its place: {plain(twin.name)}" if twin else "; not with us"))
            elif ours.section != place.section:
                self.add(cause, place.unit, name, f"in {place.section}, ours in {ours.section}")
            else:
                self.total[f"{cause}s that agree"] += 1
        for name, ours in here.items():
            if name not in there and kind(name) in ("variable", "table"):
                if ours.unit in self.new:
                    self.total[f"{kind(name)}s in units that 2002 lacks"] += 1
                elif name in self.complete:
                    self.total[f"{kind(name)}s that Complete has and 2002 lacks"] += 1
                else:
                    self.total[f"{kind(name)}s that 2002 lacks"] += 1
                    self.add(kind(name), ours.unit, name, f"{ours.section}, up to {ours.size:#x} bytes; not in 2002")

    def table(self, name: str, there: Place, known: bool) -> None:
        """Complete has the last word: its table ends where the functions end, ours is as long as the object says."""
        complete, at = 0, self.complete.get(name)
        while at and (section := self.image.section_at(self.image.dword(at) - self.image.base)) and section.name == ".text":
            complete, at = complete + 1, at + 4
        ours = next((object_.tables[name] for object_ in objects().values() if name in object_.tables), 0)
        if not known:
            self.total["tables that we lack, and Complete too" if not complete else "tables that we lack"] += 1
            if complete:
                self.add("table", there.unit, name, f"{complete} entries in Complete; not with us")
        elif not ours:
            self.total["tables of classes with another base in Complete"] += 1
        elif complete and complete != ours:
            self.total["tables with another number of entries than Complete"] += 1
            self.add("table", there.unit, name, f"{complete} entries in Complete, {ours} with us, about {there.size // 4 - 1} in 2002")
        else:
            self.total["tables that agree" + (" with Complete" if complete else ", or that nothing contradicts")] += 1

    def beside(self, name: str, other: str, there: dict, here: dict) -> bool:
        a, b = self.follows.get(there[name].name), self.follows_here.get(here[other].name)
        return a is not None and b is not None and plain(a) == plain(b)

    def strings(self) -> None:
        """Whole texts, by the checksums in their names. A name that ends before the text does is a proof all the same."""
        there: dict[str, Place] = {}
        for place in self.places:
            if text := STRING.match(place.name):
                there.setdefault(text[1], place)
        first: dict[str, tuple[str, list[str]]] = {}        # text -> our first unit, its functions there
        for unit in sorted(objects(), key=lambda unit: self.rank.get(unit, 0)):
            for name, text in objects()[unit].texts.items():
                first.setdefault(text.rstrip("\0"), (unit, objects()[unit].needs.get(name, [])))
        functions = {plain(shape.name): shape.unit for shape in self.there}
        found = set()
        for text, (unit, users) in first.items():
            paths = {HEADERS.sub(lambda _, path=path: path, text) for path in ("C:\\work\\game\\", "C:\\Work\\game\\")}
            if same := {sums(way) for path in paths for way in ways(path)} & there.keys():
                found |= same
                other = there[min(same, key=lambda name: self.rank[there[name].unit])].unit
                if other != unit and unit not in self.new and any(functions.get(user) == unit for user in users):
                    self.total["strings whose function 2002 has in that unit, but not the string"] += 1
                    early = self.rank[unit] < self.rank[other]
                    self.add("string", unit if early else other, as_there(text)[1] if HEADERS.search(text) else text,
                             f"needed by {', '.join(users)}" + (f", which has another text in 2002: there it stands first in {other}" if early
                             else f" of {unit} with us; 2002 has another inline function here that needs it"))
            else:
                self.total["strings that 2002 lacks" if unit not in self.new else "strings in units that 2002 lacks"] += 1
                if unit not in self.new:
                    self.add("string", unit, as_there(text)[1] if HEADERS.search(text) else text, "not in 2002")
        for text, place in there.items():
            if text in found:
                self.total["strings of inline functions that agree"] += 1
            else:
                self.total["strings that we lack"] += 1
                length, start = literal(place.name)
                self.add("string", place.unit, start.rstrip("\0"), f"not with us; {length - 1} characters, {text}")

    def constants(self) -> None:
        """Each object of ours against the numbers that 2002 has up to that unit, and the numbers of 2002 against that object of ours."""
        there = {place.name: place.unit for place in self.places if debug_constants.real(place.name)}
        first: dict[str, str] = {}
        for unit in sorted(objects(), key=lambda unit: self.rank[unit]):
            known = [name for name, other in there.items() if self.rank[other] <= self.rank[unit]]
            for name, users in objects()[unit].needs.items():
                if debug_constants.real(name) is None:
                    continue
                first.setdefault(name, unit)
                if name in known or unit in self.new:
                    self.total["real numbers, by unit, that 2002 can have" if name in known else "real numbers in units that 2002 lacks"] += 1
                    continue
                could = debug_constants.forms(name, known)
                self.add("constant", unit, name, f"{debug_constants.real(name).text()}, "
                         + (f"in 2002 first in {there[name]}" if name in there else "nowhere in 2002")
                         + f"; needed by {', '.join(user + self.score(user) for user in users[:4])}{' ...' * (len(users) > 4)}"
                         + (f"; could be {', or '.join(could)}" if could else ""))
        for name, unit in there.items():
            if unit not in objects() or name in first and self.rank[first[name]] <= self.rank[unit]:
                continue
            could = [f"{debug_constants.real(ours).text()} of {users[0]}" for ours, users in objects()[unit].needs.items()
                     if debug_constants.real(ours) and debug_constants.forms(ours, [name])]
            self.add("constant", unit, name, f"{debug_constants.real(name).text()}, needed here in 2002; "
                     + (f"ours first in {first[name]}" if name in first else "not with us")
                     + (f"; could stand for {', or '.join(could)}" if could else ""))

    def unnamed(self) -> None:
        """The distances between the names that both maps have in the same order."""
        longer = {}
        for ours in objects().values():
            for name, text in ours.texts.items():
                longer[name] = (len(text) + 3 & ~3) - (as_there(text)[0] + 3 & ~3)
        for section in (".rdata", ".data", ".bss"):
            theirs, ours = ([p for p in places if p.section == section] for places in (self.places, self.our_places))
            extra, shift = {}, 0
            for place in ours:
                extra[place.name] = place.at - shift        # as if our paths had the original's length
                shift += longer.get(place.name, 0)
            here = {plain(p.name): extra[p.name] for p in ours}
            common = [(p, here[plain(p.name)]) for p in theirs if plain(p.name) in here]
            kept = rising([at for _, at in common])
            for (a, at), (b, behind) in zip([common[i] for i in kept], [common[i] for i in kept[1:]]):
                if by := (behind - at) - (b.at - a.at):
                    between = [unit for unit in self.units[self.rank[a.unit]:self.rank[b.unit] + 1]]
                    self.total[f"bytes of {section} that we have {'more' if by > 0 else 'less'} between common names"] += abs(by)
                    self.add("unnamed", b.unit, plain(b.name), f"{section}: {b.at - a.at:#x} bytes from {plain(a.name)} to it, ours {by:+}"
                             + (f"; of {', '.join(between)}" if len(between) > 1 else ""))

    def run(self) -> None:
        self.by_unit = defaultdict(list)
        for shape in self.there:
            self.by_unit[shape.unit].append(shape)
        self.calls_there = {plain(shape.name): shape.calls for shape in self.there if shape.kind != "init"}
        self.calls_here = {plain(shape.name): shape.calls for shape in self.here if shape.kind != "init"}
        self.follows = {a.name: b.name for a, b in zip(self.places, self.places[1:])}
        self.follows_here = {a.name: b.name for a, b in zip(self.our_places, self.our_places[1:])}
        self.functions()
        self.order()
        self.initializers()
        self.data()
        self.strings()
        self.constants()
        self.unnamed()
        self.review()

    def review(self) -> None:
        """Take out what Complete changed. A row that covers nothing: somebody has taken the change back, or 2002's name is wrong."""
        left, used = [], set()
        for finding in self.found:
            known = {change for change in tables.changes() if change.covers(*finding[:3])}
            used |= known
            if not known:
                left.append(finding)
        self.total["differences that Complete made, by the reasons in config/reviews: debug_map.tsv and absent.tsv"] = len(self.found) - len(left)
        # absent.tsv also has the functions of three units that Complete has not at all.
        self.found, self.spent = left, [change for change in tables.changes()
                                        if change not in used and matching(sources(), change.unit)]


def swap(there: str, here: str) -> tuple[str, str]:
    """The part by which two names differ."""
    a, b = (re.split(r"[@?$]+", name) for name in (there, here))
    parts = [(x, y) for x, y in zip(a, b) if x != y] if len(a) == len(b) else []
    return parts[0] if parts else (there, here)


def rising(numbers: list[int]) -> list[int]:
    """The indices of a longest rising sequence."""
    ends, at, before = [], [], []
    for i, value in enumerate(numbers):
        place = bisect_left(ends, value)
        ends[place:place + 1] = [value]
        at[place:place + 1] = [i]
        before.append(at[place - 1] if place else -1)
    found, i = [], at[-1] if at else -1
    while i >= 0:
        found.append(i)
        i = before[i]
    return found[::-1]


def make(units: list[str]) -> None:
    """Bring the debug objects of these units up to date."""
    build.ninja(configure.configure(units), [str((cc.DEBUG / f"{unit}.obj").relative_to(ROOT)) for unit in units])


def renew() -> int:
    """Bring the debug objects that all checkouts share up to date."""
    if debug_link.main_checkout() != ROOT:
        raise SystemExit(f"[debug-map] the common debug objects are those of {debug_link.main_checkout()}")
    old = [unit for unit in sources() if not (cc.DEBUG / f"{unit}.obj").is_file() or not debug_link.current(cc.DEBUG, unit)]
    if old:
        make(old)
    print(f"[debug-map] {len(old)} of {len(sources())} debug objects compiled")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 debug-map", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*", help="show what differs in it")
    parser.add_argument("--cause", choices=CAUSES, help="show everything of one cause")
    parser.add_argument("--text", metavar="TEXT", help="whether 2002 has this text in an inline function, by its length and checksum")
    parser.add_argument("--numbers", action="store_true", help="where the numbers of the initializers leave those of 2002")
    parser.add_argument("--renew", action="store_true", help="compile the debug objects that all checkouts share")
    parser.add_argument("--open", action="store_true", help="the functions with another form in 2002, with what was tried")
    parser.add_argument("--clue", choices=list(clues.TEXT), help="with --open: only the open functions with this clue (homm4.sema.clues)")
    parser.add_argument("--write-readme", action="store_true", help="the same for the whole game, as docs/todos/debug-forms.md")
    parser.add_argument("--versions", action="store_true", help="config/retail/older-versions.tsv from the programs 1.1 and 2.2")
    args = parser.parse_args(argv)
    if args.renew:
        return renew()
    if args.versions:
        return older.write()
    if args.write_readme:
        return open_forms.write()
    if args.text:
        known = {match[1]: place for place in tables.places() if (match := STRING.match(place.name))}
        found = [known[sums(way)] for way in ways(args.text) if sums(way) in known]
        print("\n".join(f"[debug-map] {place.unit}: {literal(place.name)[1]}" for place in found) or "[debug-map] 2002 has no such text")
        return 0
    if strangers := [unit for unit in args.unit if unit not in sources()]:
        raise SystemExit(f"[debug-map] config/units.toml has no unit {', '.join(strangers)}")
    if len(args.unit) > hold.MANY:
        raise SystemExit(f"[debug-map] {len(args.unit)} units: name at most {hold.MANY}")
    if args.open:
        return open_forms.show(args.unit, args.clue)
    if args.numbers:
        print("\n".join(line for unit in args.unit for line in debug_numbers.show(unit)))
        return 0
    if args.unit:
        make(args.unit)
    chosen = debug_link.choose()
    if chosen != debug_link.linked() and (code := debug_link.run(chosen=chosen)):
        return code
    maps = Maps()
    maps.run()
    found = sorted(maps.found, key=lambda f: (maps.rank.get(f.unit, 0), CAUSES.index(f.cause)))
    if args.unit or args.cause:
        for finding in found:
            if (not args.unit or finding.unit in args.unit) and (not args.cause or finding.cause == args.cause):
                print(f"{finding.unit}: {finding.cause:<12} {finding.name}\n    {finding.text}")
        return 0
    count = defaultdict(Counter)
    for finding in found:
        count[finding.unit][finding.cause] += 1
    print(f"{'unit':<38}" + "".join(f"{cause:>13}" for cause in CAUSES))
    for unit in sorted(count, key=lambda unit: maps.rank.get(unit, 0)):
        print(f"{unit:<38}" + "".join(f"{count[unit][cause] or '-':>13}" for cause in CAUSES))
    causes = Counter(finding.cause for finding in found)
    print("[debug-map] " + ", ".join(f"{causes[cause]} {cause}" for cause in CAUSES))
    for what, number_ in maps.total.items():
        print(f"[debug-map] {number_:>8,} {what}")
    for change in maps.spent:
        print(f"[debug-map] config/reviews has a spent row: {change.cause} {change.unit} {change.name}")
    for (there, here), number_ in maps.swaps.most_common(12):
        print(f"[debug-map] {number_:>8} names with {there} there and {here} with us")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
