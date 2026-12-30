"""homm4 link --exact [KINDS] - our objects, linked with what only chance decided in the original: the byte-identical executable.

`homm4 link` is the stock LINK with our objects as they are. This link tells a copy of LINK what the source cannot say: which of several
equal functions it kept, and where the compiler's memory happened to lie when it wrote an object. Its tables are the list of that.
Structure that is recovered goes into the source and shortens them; a line that only fits the bytes belongs here, not into the source.

    build/link/*                  the objects, libraries and resources of the last `homm4 link`
        |  a copy of each object that a decision is about, with other numbers in its tables; all others are links
    build/link/exact/            and a copy of LINK.EXE that can read one of them
        |  LINK merges, lays out, pads and fills in the addresses
    build/link/exact/heroes4.exe     `homm4 link-diff --image build/link/exact` compares it with the original

Both links use the same inputs. For the editor these include the parts of Objective Toolkit and Foundation from the installed
executable. The tables contain no code from it.
What the copies have otherwise is only in the tables of the objects:

    fold        LINK keeps one of several equal functions: the first one of a list that it sorts by length and number of relocations.
                The sort is not stable, so one function more or fewer anywhere in the program changes the choice everywhere. Where
                that first one is not the copy that the original kept (config/exact/fold.tsv), the section of the right copy gets
                MARK as its number of source lines, of which our objects have none. LINK's copy sorts as LINK does and then moves
                the marked functions in front of the others of their length; what has no row comes out as in `homm4 link`.
                Equal functions that lead to other equal ones become one or not by their order in that list (homm4.build.turns).
                Where that needs more than a mark, config/exact/turn.tsv has the functions that go in front of all others, in order.
                To drop it: every function that LINK saw in the original and dropped (docs/reference/linked-objects.md)
    checksum    LINK merges equal functions only if the compiler wrote the same checksum for them, and for an adjustor that depends on
                the one behind it in the object. The adjustors of config/exact/checksum.tsv get their place in the original as checksum:
                one place, one number.
                To drop it: the order of the adjustors in adventure_ai, actor and their neighbours, which follows from where the compiler
                had the classes in its memory (docs/matching/README.md)
    text        LINK lays the sections of an object as they stand in it. Those functions that stand elsewhere in the original go behind
                another one of the same object (config/exact/order.tsv), with their exception parts; a row moves a whole block of
                functions that stand side by side in ours and there.
                To drop it: the source of the unit. A function of its own stands where it is defined, an inline one where the unit first
                needs it.
    data        The same for strings, tables, type information and the records of the exceptions.
                To drop it: mostly the same reasons, since these follow the functions that need them
    bss         The compiler puts the uninitialized variables of a unit into one section, by a hash of their names. The guard `$S30` of
                a static in a function has a number in its name that counts what was declared in front. So a variable of ours whose name
                is not the original's, or a guard behind other headers, stands at another offset. Those of config/exact/bss.tsv get the
                original's (homm4.build.bss), where the length of the section follows from what stands behind it. LINK places the common
                variables, those of inline functions, in the order in which the objects name them, and a row says that order.
                To drop it: the names of the variables and the declarations in front of the unit (docs/matching/README.md)
    mark        This kind changes a byte of an object and no order. Of the classes of a unit that have a base twice the compiler calls
                at most one ambiguous in its ??_R3, the one whose record lay lowest in its memory. Where our object has the mark on
                another class than the original (config/exact/mark.tsv), the copy gets the original's attributes.
                To drop it: nothing in the source says it; the place of the memory is chance (docs/matching/README.md)

docs/todos/order-of-sections.md has text, data and bss by unit, the first two with what stands in front there and in ours.
docs/reference/exact-link.md says more.
"""
from __future__ import annotations

import shutil
import time
from bisect import bisect_right
from collections import Counter, defaultdict
from collections.abc import Iterator
from contextlib import contextmanager
from operator import itemgetter
from pathlib import Path
from typing import NamedTuple

from homm4 import model
from homm4.build import bss, chosen, exact_page, link_diff, marks, merged, turns, vendor
from homm4.build.link import IMAGE, name_source, stale
from homm4.build.beside import Beside, OurNames
from homm4.build.laid import Laid
from homm4.census import eh, loading
from homm4.census import libraries as census
from homm4.census.link_order import in_order
from homm4.compare.order import THUNK
from homm4.compile import cc
from homm4.compile.claims import CLAIMS
from homm4.core import coff, exact_link, image, tables, tsv, wine
from homm4.core.exact_link import KINDS, Doubts, parts
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC, find_ci, sources, toolchain

LIMIT = 1800                                    # seconds, as in homm4.build.link
FOLDER = IMAGE.parent / "exact"
TABLES = ROOT / image.path("config/exact")
RESPONSE = IMAGE.with_suffix(".rsp").name
FOLD, CHECKSUMS, ORDER, MARKS = (TABLES / name for name in (exact_link.FOLD, exact_link.CHECKSUMS, exact_link.ORDER, exact_link.MARKS))
TURNS, VARIABLES = TABLES / exact_link.TURNS, TABLES / exact_link.VARIABLES
HEAD = ("GENERATED: `homm4 link --exact --write` makes it again. What the exact link tells LINK (homm4.build.exact, "
        "homm4.core.exact_link); `homm4 clean` copies it for the source branch, and no other step reads it.\n")
if not image.IS_GAME:
    HEAD = (f"GENERATED: `{image.command()} link --exact --write` records the editor link decisions. "
            "These tables describe the current comparison with the original editor.\n")
FOLD_HEAD = HEAD + """Which one of several equal functions the original kept, where the stock LINK keeps another one of ours: rva is
its place there, unit and name are the copy of ours. A choice that LINK makes right by itself has no row."""
TURN_HEAD = HEAD + """Equal functions that lead to other equal ones: these stand in front of all others of their length, in this order, so that
LINK makes one function of those that are one in the original, and of no others (homm4.build.turns). rva is the place there."""
ORDER_HEAD = HEAD + """What stands at another place inside its object than in the original, by blocks: sections that stand side by
side in ours and in the original, in the same order. rva is the place of the first one there. The block from `name` through `last`
(empty for a block of one) goes behind `behind`, - for the front, row by row. In ours it stands behind `was`."""
CHECKSUM_HEAD = HEAD + "The functions at the places where LINK merges more or less of ours than in the original: rva is the place there."
MARK_HEAD = HEAD + """The descriptors (??_R3) whose attributes in our object are not the original's: this kind changes a byte in the copy of
the object, no order. rva is the place in the original, ours and original are the attributes: 5 calls a base ambiguous, 1 does not."""
BSS_HEAD = HEAD + """The uninitialized variables that stand elsewhere inside their object than in the original: rva is the place there.
.bss: the unit's own variables. place is the offset there and was the one in ours; `-` is all of them, with their length.
common: those that LINK places behind all objects. place and was are the numbers among those of the object."""
ADVICE = f"`{image.command()} link --exact --write` renews the tables"


Key = tuple[str, str]                           # the unit of a static or `-`, and the name as in symbol_names.tsv


class Entry(NamedTuple):
    """A function in a section of its own, as LINK lists it."""
    unit: str
    section: int                                # from 1
    name: str                                   # as in symbol_names.tsv
    static: bool
    own: tuple                                  # what must agree with another one: the name and flags of the section, the kind, the
                                                # checksum, the bytes
    refers: tuple[tuple[int, str, str], ...]    # (offset, and the key of what stands there)

    @property
    def length(self) -> tuple[int, int]:
        return len(self.own[-1]), len(self.refers)


def key_of(unit: str, symbol: coff.Symbol) -> Key:
    if symbol.storage == coff.WEAK:             # a deleting destructor for arrays, which nobody has written: LINK takes the usual one
        return "-", model.plain(symbol.name.replace("??_E", "??_G", 1))
    return "-" if symbol.storage == coff.EXTERNAL else unit, model.plain(symbol.name)


def entries(unit: str, object_: coff.Coff) -> list[Entry]:
    found = []
    for number, symbol, (checksum, _, kind) in exact_link.functions(object_):
        static, section = symbol.storage == coff.STATIC, object_.sections[number - 1]
        refers = tuple((fixup.offset, *key_of(unit, fixup.symbol)) for fixup in section.relocations)
        found.append(Entry(unit, number, model.plain(symbol.name), static,
                           ((section.name, section.flags), 0 if static else kind, checksum, section.data), refers))
    return found


@contextmanager
def timed(what: str) -> Iterator[None]:
    start = time.monotonic()
    yield
    print(f"[exact] {what}: {time.monotonic() - start:.0f} s", flush=True)


def runtime() -> dict[str, Path]:
    """The libraries that have several equal functions of their own: Microsoft's, and SmartHeap, which `homm4 link` builds."""
    found = {Path(path).stem.lower(): toolchain(compiler) / path for compiler, path in census.archives()}
    return found | {name: path for name in exact_link.VENDORS if (path := FOLDER.parent / f"{name}.lib").is_file()}


def objects(images: link_diff.Images) -> Iterator[tuple[str, coff.Coff]]:
    """What LINK reads: the units, and `libcmt/throw` for a member of the runtime's libraries that it loaded."""
    for unit in tables.link_order():
        if unit.unit in sources() and unit.lib == "-":
            yield unit.unit, coff.Coff.read(cc.BASE / f"{unit.unit}.obj")
    # In the order of loading, for of functions with one name LINK takes the first that it meets.
    order = {module: at for at, (module, _) in enumerate(chosen.taken(*chosen.command_line(images.folder)))}
    loaded, names = ({(symbol.library.lower(), getattr(symbol, what)) for symbol in images.symbols} for what in ("object", "name"))
    found = []
    for library, path in runtime().items():
        for name, body in coff.members(path):
            object_, short = coff.Coff.parse(body, name), name.removesuffix(".obj")
            own = [symbol.name for symbol in object_.symbols if symbol.section > 0 and symbol.storage == coff.EXTERNAL]
            if (library, short) in loaded or own and all((library, other) in names for other in own):      # all merged into others
                found.append((f"{library}/{short}", object_))
    yield from sorted(found, key=lambda member: order.get(member[0], len(order)))


def archive(unit: tables.Unit) -> str:
    """The library for an interval of the compiler's code. A second search can put the same library in several intervals."""
    return "ctl3d32s" if unit.lib == "ctl3d" else unit.lib


def stands_in(unit: str, rva: int) -> bool:
    """Whether the original's function there can be one of this object."""
    library, _, name = unit.rpartition("/")
    home = tables.unit_of(rva)
    if not library or library in exact_link.VENDORS:
        return home == name
    # The game's single runtime interval includes both C and C++. The
    # editor has a separate interval for each, and a second run of libcmt.
    if image.IS_GAME:
        return home == "runtime" and library in exact_link.RUNTIME
    return any(row.unit == home and archive(row) == library for row in tables.link_order())


def table_slots(images: link_diff.Images) -> dict[Key, int]:
    """Where the original has a function by the slots of the virtual tables in our objects: slot for slot the table there leads to it.
    An image cannot say this of two functions that it merged, an object can. Left out is what two tables send to two places."""
    there = {row["name"]: int(row["rva"], 16) for row in tsv.read(images.named) if row["name"].startswith("??_7")}
    found = defaultdict(set)
    for unit, object_ in objects(images):
        for symbol in object_.symbols:
            if symbol.section > 0 and symbol.name in there:
                for fixup in object_.sections[symbol.section - 1].relocations:
                    if fixup.offset >= symbol.value:
                        rva = images.theirs.dword(there[symbol.name] + fixup.offset - symbol.value) - images.theirs.base
                        if images.theirs.in_text(rva):
                            found[key_of(unit, fixup.symbol)].add(rva)
    return {key: min(places) for key, places in found.items() if len(places) == 1}


def original_places(images: link_diff.Images) -> tuple[dict[Key, int], dict[Key, int], set[int]]:
    """Where the original has each function: by our tables of names, then what only the virtual tables of the last `homm4 link` say, since
    a slot of ours leads to the same function there, then the same by the tables in the objects, for what that image merged. And the
    places of all that is one in one image and several in the other."""
    known = {(row["scope"], model.plain(row["name"])): int(row["rva"], 16) for row in tsv.read(model.OUTPUT)
             if row["kind"] in ("function", "fold")}
    known |= {("-", name): int(match[1], 16) for symbol in images.symbols if (match := link_diff.STAGED.fullmatch(name := symbol.name))}
    there, here = defaultdict(set), defaultdict(set)
    for original, ours in merged.slots(images):
        there[ours].add(original)
        here[original].add(ours)
    wrong = {rva for rva, places in here.items() if len(places) > 1}
    wrong |= {rva for places in there.values() if len(places) > 1 for rva in places}
    shown = {}
    for symbol in images.symbols:
        key = symbol.object if symbol.static else "-", model.plain(symbol.name)
        if symbol.function and key not in known and len(there[symbol.rva]) == 1:
            shown[key], = there[symbol.rva]
    for key, rva in table_slots(images).items():
        if key not in known:
            shown.setdefault(key, rva)
    return known, shown, wrong


def longest_row(places: dict[int, dict[int, bool]]) -> dict[int, int]:
    """Each place with the sections that can stand there, and whether our tables have the name -> one section for as many places as
    possible, all in rising order; of rows of one length the one with the most names of the tables."""
    size = max((section for choice in places.values() for section in choice), default=0) + 1
    best: list[tuple] = [(0, 0, None)] * (size + 1)         # a tree of the best rows that end in front of a section: (length, names, row)
    for rva in sorted(places):
        rows = []
        for section, named in places[rva].items():
            row, at = best[0], section
            while at > 0:
                row, at = max(row, best[at], key=itemgetter(0, 1)), at & (at - 1)
            rows.append((section, (row[0] + 1, row[1] + named, (rva, section, row[2]))))
        for section, row in rows:                           # behind the search, so no place comes twice into a row
            at = section + 1
            while at <= size:
                best[at] = max(best[at], row, key=itemgetter(0, 1))
                at += at & -at
    row, at = best[0], size
    while at > 0:
        row, at = max(row, best[at], key=itemgetter(0, 1)), at & (at - 1)
    found, step, behind = {}, row[2], size
    while step:                                             # from the back: the first copy that fits, where several do
        rva, _, step = step
        front = step[1] if step else -1
        found[rva] = behind = min((not named, section) for section, named in places[rva].items() if front < section < behind)[1]
    return found


def candidates(images: link_diff.Images) -> dict[Key, Entry]:
    """The functions LINK can keep in a fold. A discarded public function can still affect the sort (chosen.places)."""
    # The map gives even the public names that lost a fold. A missing
    # one was discarded, like the editor's on_removing_object which is
    # equal to the surviving on_floating_object. For statics the map
    # can repeat the winner's object for every copy (libcmt's _strncnt).
    live = {model.plain(symbol.name) for symbol in images.symbols if symbol.function}
    everything: dict[Key, Entry] = {}
    for unit, object_ in objects(images):
        for entry in entries(unit, object_):
            if entry.static or entry.name in live:
                everything.setdefault((unit if entry.static else "-", entry.name), entry)   # LINK takes the first of a name
    return everything


def standing(program: Pe) -> dict[int, tuple[str, int]]:
    """The place of a library's function there -> its object and section, as the order of loading shows them (homm4.census.loading).
    Nothing without a table of that order: the game's runtime has none."""
    if not loading.TABLE.is_file():
        return {}
    return {place.at: (f"{Path(place.section.library).stem}/{Path(place.section.member).stem}".lower(), place.section.order)
            for place in loading.placed(program, program.text.rva, eh.Band(program).start) if place.how == loading.ORDER}


class Decided(NamedTuple):
    fold: list[tuple]
    checksum: list[tuple]
    choices: dict[int, tuple[Entry, list[Entry]]]       # place there -> our copy that stands for it, and all that are equal to it
    functions: dict[Key, Entry]                         # all of ours that can become one with another
    there: dict[Key, int]                               # their places in the original, as far as they are known


def decide() -> Decided:
    """The rows of fold.tsv, each function of the original that was several in our objects, or to which another one of ours is equal as far
    as LINK can see; and those of checksum.tsv, all functions at the places where LINK merged more or less than in the original, unless the
    objects of today are right there: the last `homm4 link` can be older than they are. For `needed`: each row's copy with all that
    are equal to it."""
    images = link_diff.Images(FOLDER.parent)
    written, shown, wrong = original_places(images)
    known: dict[Key, object] = shown | written          # later also the first of its equals, for what has no place there

    def one(scope: str, name: str) -> object:
        return known.get((scope, name), known.get(("-", name), (scope, name)))

    everything = candidates(images)
    keys = {(entry.unit.lower(), entry.section): key for key, entry in everything.items() if "/" in entry.unit}
    stands = {rva: keys[section] for rva, section in standing(images.theirs).items() if section in keys}
    stands |= {int(match[1], 16): key for key in everything if (match := link_diff.STAGED.fullmatch(key[1]))}
    places = {key: place for key in everything if isinstance(place := one(*key), int)}
    while True:                                 # until nothing more becomes equal by what it calls
        like, learned = defaultdict(list), False
        for key, entry in everything.items():
            like[entry.own, tuple((offset, one(*target)) for offset, *target in entry.refers)].append(key)
        for equal in like.values():
            first = min((places[key] for key in equal if key in places), default=equal[0])
            for key in equal:
                if key not in places and one(*key) != first:
                    known[key], learned = first, True
        if not learned:
            break
    at = defaultdict(list)
    for key, entry in everything.items():
        at[one(*key)].append((key not in written and (entry.unit, entry.name) not in written, entry))
    alone = defaultdict(list)                   # what no other is equal to: (section, place)
    for rva, equal in at.items():
        if isinstance(rva, int) and len(equal) == 1 and stands_in((entry := equal[0][1]).unit, rva):
            alone[entry.unit].append((entry.section, rva))

    def strange(entry: Entry, rva: int) -> tuple[int, int]:
        """How many functions of its object stand on the other side of it there, and how far the next one is."""
        others = alone[entry.unit]
        return (sum((section < entry.section) != (other < rva) for section, other in others),
                min((abs(other - rva) for _, other in others), default=len(images.theirs.data)))

    #: Which copy the stock link kept of the runtime's functions, and the places there of what stands around it in ours.
    system = runtime().keys() - set(exact_link.VENDORS)
    intervals = {row.unit for row in tables.link_order() if archive(row) in system}
    kept_by_stock, line = {}, sorted({(symbol.rva, model.plain(symbol.name), symbol.library.lower(), symbol.object)
                                      for symbol in images.symbols if symbol.function and symbol.library.lower() in system})
    fixed = [(here, written["-", name]) for here, name, *_ in line if ("-", name) in written and len(at.get(written["-", name], ())) < 2]
    for here, name, library, object_ in line:
        after = bisect_right(fixed, (here, 0))
        low, high = fixed[after - 1][1] if after else 0, fixed[after][1] if after < len(fixed) else len(images.theirs.data)
        kept_by_stock[name] = f"{library}/{object_}", low, high

    def not_there(entry: Entry, rva: int) -> int:
        """For an object of the runtime in which nothing else stands: 0 if the stock link has this copy, and between the functions that
        surround the place there, 2 if it has it between others, 1 if it has another copy."""
        unit, low, high = kept_by_stock.get(entry.name, ("", 0, 0))
        return 1 if unit != entry.unit else 0 if low < rva < high else 2

    near = defaultdict(dict)                    # the unit of a place -> the place -> the copies that can stand there
    for rva, equal in at.items():
        if isinstance(rva, int) and len(equal) > 1 and (own := [pair for pair in equal if stands_in(pair[1].unit, rva)]):
            near[tables.unit_of(rva)][rva] = own
    fold, choices = [], {}
    for unit, there in near.items():
        row = {} if unit in intervals else longest_row({rva: {section: True} for section, rva in alone[unit]} | {
            rva: {entry.section: not unknown for unknown, entry in equal} for rva, equal in there.items()})
        for rva, equal in there.items():
            _, kept = min(equal, key=lambda pair: (row.get(rva) != pair[1].section, pair[0] and "/" not in pair[1].unit,    # the tables
                                                   *strange(pair[1], rva), not_there(pair[1], rva), pair[1].section))  # have one name of
            if rva in stands and any(entry is everything[stands[rva]] for _, entry in at[rva]):
                kept = everything[stands[rva]]
            fold.append((rva, kept.unit, kept.name))                                                                    # the runtime's
            choices[rva] = kept, [entry for _, entry in at[rva]]
    apart = {rva for equal in like.values() if len(there := {places[key] for key in equal if key in places}) > 1 for rva in there}
    checksum = [(rva, entry.unit, entry.name) for rva in wrong if rva in apart or len({entry.own for _, entry in at[rva]}) > 1
                for _, entry in at[rva]]
    here = {(symbol.object if symbol.static else "-", model.plain(symbol.name)): symbol.rva for symbol in reversed(images.symbols)}
    outside = {key: ("=", f"{rva:#x}") for key, rva in here.items() if key not in everything}      # as the stock LINK merged it
    return Decided(*([(f"{rva:#x}", unit, name) for rva, unit, name in sorted(rows)] for rows in (fold, checksum)), choices, {
        key: entry._replace(refers=tuple((offset, *outside.get((scope, name), (scope, name))) for offset, scope, name in entry.refers))
        for key, entry in everything.items()}, places)


class Listing:
    """LINK's sorted list (homm4.build.chosen) for the files of the folder, in which the sections of an object can have another order."""

    def __init__(self) -> None:
        self.places = chosen.places(FOLDER)
        self.numbers: dict[str, dict[str, int]] = {}
        #: the sections of the initializers `_$E`: LINK cannot merge them and does not list them, but they take their place
        self.initializers: dict[str, list[int]] = {}

    def section(self, entry: Entry) -> int | None:
        """Where the function stands in the folder's copy of its object."""
        if "/" in entry.unit:
            return entry.section
        if entry.unit not in self.numbers:
            object_ = coff.Coff.read(FOLDER / f"base/{entry.unit}.obj")
            self.numbers[entry.unit] = {other.name: other.section for other in reversed(entries(entry.unit, object_))}
            self.initializers[entry.unit] = [number for number, _, name in parts(object_)[0] if name.startswith(exact_link.INITIALIZER)]
        return self.numbers[entry.unit].get(entry.name)

    def place(self, entry: Entry) -> int | None:
        return self.places.get((entry.unit, self.section(entry)))


def needed(rows: list[tuple], choices: dict[int, tuple[Entry, list[Entry]]], listing: Listing) -> list[tuple]:
    """The rows that the stock LINK does not make true by itself, for the objects as they stand in the folder. `chosen` gives LINK's
    sorted list, and of the copies that are equal the first one of it stays. A row is left out if that one is the row's own copy, or
    one of the same object with nothing but other copies of it between the two: then the same bytes come to stand at the same
    address. A row whose copies the list does not have stays."""
    functions = defaultdict(list)               # the object -> the sections of all its functions
    for module, number in listing.places:
        functions[module].append(number)

    stay = []
    for row in rows:
        kept, equal = choices[int(row[0], 16)]
        listed = [(place, entry) for entry in equal if (place := listing.place(entry)) is not None]
        first = min(listed, key=itemgetter(0))[1] if listed else None
        if first is not None and first is not kept and first.unit == kept.unit:
            low, high = sorted((listing.section(first), listing.section(kept)))
            copies = {listing.section(entry) for entry in equal if entry.unit == kept.unit}
            others = functions[kept.unit] + listing.initializers.get(kept.unit, [])
            first = kept if all(number in copies for number in others if low < number < high) else first
        if first is not kept:
            stay.append(row)
    return stay


def in_turn(decided: Decided, fold: list[tuple], listing: Listing) -> list[tuple]:
    """The rows of turn.tsv. `fold`: the rows of fold.tsv, whose functions stand in front of their equals already."""
    ours, marked = {row.unit for row in tables.link_order() if row.lib == "-"}, {(unit, name) for _, unit, name in fold}
    told = {(unit, name): int(rva, 16) for rva, unit, name in decided.checksum}         # LINK reads these checksums
    # What leads to a static of its object is equal to nothing for LINK: five pairs of the game stand side by side for that reason.
    functions = {key: entry._replace(own=(*entry.own[:2], told.get((entry.unit, entry.name), entry.own[2]), entry.own[3]), refers=tuple(
        (offset, scope, name) if scope in ("-", "=") else (offset, *key) for offset, scope, name in entry.refers))
                 for key, entry in decided.functions.items()}
    order = sorted((key for key, entry in functions.items() if listing.place(entry) is not None), key=lambda key: (
        (entry := functions[key]).length, (entry.unit, entry.name) not in marked, listing.place(entry)))
    front = turns.first(order, functions,
                        {key: rva for key, rva in decided.there.items() if "/" not in functions[key].unit and tables.unit_of(rva) in ours},
                        {rva: (kept.unit if kept.static else "-", kept.name) for rva, (kept, _) in decided.choices.items()})
    if front is None:
        print("[exact] no order of the equal functions was found that gives the original's groups")
    return [(f"{decided.there[key]:#x}", functions[key].unit, key[1]) for key in front or ()]


def blocks(names: list[str]) -> list[int]:
    """Of the adjustors of an object, in its order: the number of the block that each belongs to. The compiler writes the adjustors of a
    class as one block that begins with its deleting destructors."""
    found, number, owner = [], 0, None
    for name in names:
        if name.startswith(("??_E", "??_G")):
            class_ = name[4:THUNK.search(name).start()]
            if class_ != owner:
                number, owner = number + 1, class_
        found.append(number)
    return found


def with_merged(equal: list[tuple[int, str]], names: list[str]) -> list[tuple[tuple[int, int], str]]:
    """The functions of an object that have a place in the original, and with them the adjustors that have none because LINK merged them
    with an equal one: such a one stays inside the block of its class, behind the adjustor in front of it (in front of the first one, if
    the block begins with it), and only whole blocks move. The deleting destructor and the destructor, which the first adjustor needs,
    stand inside the block, and such a one stays behind them, too. `names`: every function of the object in its order. The key of each
    is its place and how far from it it stands."""
    place = {name: there for there, name in equal}
    thunks = [name for name in names if THUNK.search(name)]
    block = dict(zip(thunks, blocks(thunks)))
    first: dict[int, int] = {}                          # the first place in each block
    for name in thunks:
        if name in place:
            first.setdefault(block[name], place[name])
    found, last, ahead = [], {}, Counter(block[name] for name in thunks)
    open_, behind = None, defaultdict(list)             # the block that the walk is in, and the places of its adjustors still to come
    for name in reversed(thunks):
        if name in place:
            behind[block[name]].append(place[name])
    for name in names:
        if name in place:
            key = (place[name], 0)
        elif name in block and block[name] in last:
            key = (last[block[name]][0], last[block[name]][1] + 1)
        elif name in block and block[name] in first:
            key = (first[block[name]], -ahead[block[name]])     # in front of the first of its block that has a place
        else:
            continue                                    # nothing of its block has a place: it stays where it is
        if name in block:
            open_ = block[name]
            ahead[open_] -= 1
            if key[1] >= 0:
                last[open_] = key
            if name in place:
                behind[open_].pop()
        elif open_ in last and last[open_][0] < key[0] < min(behind[open_], default=key[0] + 1):
            last[open_] = key
        found.append((key, name))
    return found


def order(laid: Laid, fold: list[tuple]) -> tuple[list[tuple[str, ...]], dict[tuple[str, str, str], list[str]]]:
    """The rows of order.tsv, from the last exact link, and for the page the names of each row's block by (unit, section, name). A block
    is a run of sections of one name that stand side by side in the object and in the original, in the same order. The sections
    that make a longest row in order already stay, as few move as possible, and what moves is a row for each block of it. An adjustor
    without a place of its own has 0x0 as rva.
    `laid`: the image of that link. `fold`: every choice among equal functions, also those that fold.tsv leaves out because the stock
    LINK makes them by itself: each says which copy of a unit stands where, and LINK's map does not."""
    rows, members = [], {}
    mine = laid.beside.mine
    where = {key: here for here, names in mine.names.items() for key in names}
    kept = {(unit, name): int(rva, 16) for rva, unit, name in fold}
    for unit in laid.beside.images.units:
        object_ = coff.Coff.read(cc.BASE / f"{unit.unit}.obj")
        found, functions, beside = defaultdict(list), [], defaultdict(dict)
        # The section of a virtual table begins with the pointer to the type information, 4 bytes in front of the name.
        into = {(symbol.section, exact_link.plain(symbol.name)): symbol.value for symbol in object_.symbols if symbol.section > 0}
        if (number := exact_link.own_variables(object_)[0]) and (copy := FOLDER / f"base/{unit.unit}.obj").is_file():
            into |= {(number, name): symbol.value for name, symbol in exact_link.own_variables(coff.Coff.read(copy))[1].items()}
        for number, section, name in parts(object_)[0]:
            beside[section].setdefault(name, len(beside[section]))      # its place among the sections of this name
            if section == ".text":
                functions.append(name)
            here = next((where[key] for key in ((unit.unit, name), ("-", name)) if key in where), None)
            if section == ".text":                      # LINK's map has the unit of a name, not of the copy that it kept
                there = {kept[unit.unit, name]} if (unit.unit, name) in kept else laid.places.get(here, ())
                mine_too = [rva for rva in there if tables.unit_of(rva) == unit.unit]
            else:
                start = None if here is None else here - into.get((number, name), 0)
                mine_too = [laid.data.moved[start] + here - start] if start in laid.data.moved and \
                    mine.sections[start][0] == unit.unit else ()
            if len(mine_too) == 1:
                found[section].append((*mine_too, name))
        for section, equal in found.items():
            taken = {there: name for there, name in reversed(equal)}            # LINK drops the other copies, wherever they stand
            taken |= {there: name for there, name in equal if section == ".text" and (unit.unit, name) in kept}
            placed = [(there, name) for there, name in equal if taken[there] == name]
            keyed = with_merged(placed, functions) if section == ".text" else [((there, 0), name) for there, name in placed]
            rank = {key: at for at, key in enumerate(sorted(key for key, _ in keyed))}
            stay = {keyed[index] for index in in_order([rank[key] for key, _ in keyed])}
            blocks_: list[list[tuple]] = []             # of what does not stay
            for pair, last in zip(keyed, [None, *keyed]):
                if pair not in stay:
                    together = last and last not in stay and rank[pair[0]] == rank[last[0]] + 1 and \
                        beside[section][pair[1]] == beside[section][last[1]] + 1
                    blocks_[-1].append(pair) if together else blocks_.append([pair])
            wanted, was = sorted(keyed), dict(zip(keyed, [((0, 0), "-"), *keyed]))
            before = dict(zip(wanted, [((0, 0), "-"), *wanted]))
            for block in sorted(blocks_):
                (place, apart), name = block[0]
                rows.append((f"{0 if apart else place:#x}", unit.unit, section, name, block[-1][1] if len(block) > 1 else "",
                             before[block[0]][1], was[block[0]][1]))
                members[unit.unit, section, name] = [other for _, other in block]
    return sorted(rows, key=itemgetter(1)), members             # by unit; inside a unit the rows keep their order


def came_true(doubts: Doubts) -> None:
    """Hold the image against the decisions: each function and table stands where the original has it. A choice among equal functions that
    is no longer needed does not show here, since LINK's map does not have the static functions that it merged; `needed` leaves it out
    when the table is made."""
    images = link_diff.Images(FOLDER)
    where = {(symbol.object if symbol.static else "-", model.plain(symbol.name)): symbol.rva for symbol in images.symbols}
    tables_ = dict.fromkeys((FOLD, CHECKSUMS, ORDER), where)
    if VARIABLES.is_file():                             # LINK's map has no static variables
        tables_[VARIABLES] = {name: here for here, names in OurNames(images).names.items() for name in names}
    for table, where in tables_.items():
        for row in tsv.read(table):
            if not int(row["rva"], 16) or row["name"] == exact_link.WHOLE:      # an adjustor that LINK merged: it has no place of its own
                continue
            rva = where.get((row["unit"].rpartition("/")[2], row["name"]), where.get(("-", row["name"])))
            if rva is not None and rva != int(row["rva"], 16):
                doubts.add(f"stands at {rva:#x} and not at {row['rva']}", table.name, row["unit"], row["name"])


def prepare(kinds: tuple[str, ...], doubts: Doubts) -> None:
    """The folder that LINK runs in: links to what the last `homm4 link` read, and the copies in which a decision is written."""
    given = FOLDER.parent
    if not (given / RESPONSE).is_file():
        raise SystemExit(f"[exact] run `{image.command()} link` first: this link reads the same files")
    shutil.rmtree(FOLDER, ignore_errors=True)
    (FOLDER / "base").mkdir(parents=True)
    libraries = runtime()
    for path in given.iterdir():
        if path.suffix in (".obj", ".lib", ".res") and path not in libraries.values():
            (FOLDER / path.name).symlink_to(path)
    (FOLDER / model.OUTPUT.name).symlink_to(model.OUTPUT)
    decisions, lines = exact_link.read(TABLES, kinds), []
    for library, path in libraries.items():
        (FOLDER / path.name).write_bytes(exact_link.library(library, path, decisions, doubts))
    for line in (given / RESPONSE).read_text().splitlines():
        if line.startswith("..\\"):
            unit = Path(line.replace("\\", "/")).stem
            source, copy, line = cc.BASE / f"{unit}.obj", FOLDER / f"base/{unit}.obj", f"base\\{unit}.obj"
            data = exact_link.changed(unit, source.read_bytes(), decisions, doubts)
            copy.symlink_to(source) if data is None else copy.write_bytes(data)
        lines.append(line)
    (FOLDER / RESPONSE).write_text("\n".join(lines) + "\n")
    print(f"[exact] fold: {sum(map(len, decisions.ranks.values())):,} functions where LINK would keep another copy, the original's goes "
          f"first; checksum: {sum(map(len, decisions.merged.values()))}; order: {sum(map(len, decisions.moved.values())):,} blocks of "
          f"sections; bss: {sum(map(len, decisions.variables.values()))} variables; "
          f"mark: {sum(map(len, decisions.attributes.values()))} descriptors")


def link() -> tuple[int, str]:
    """Start the copy of LINK, as homm4.build.link starts LINK."""
    tree, image = toolchain(SPEC["toolchain"]["default"]) / "bin", FOLDER / IMAGE.name
    for name in exact_link.PARTS:
        shutil.copyfile(find_ci(tree, name), FOLDER / name)
    (FOLDER / "link.exe").write_bytes(exact_link.linker(find_ci(tree, "link.exe").read_bytes()))
    return wine.run([str(FOLDER / "link.exe"), "@" + RESPONSE], cwd=FOLDER, outputs=[image], clock=Pe(VIEW).stamp, limit=LIMIT,
                    native=True, LIB=wine.windows(FOLDER) + ";" + vendor.folders())


def run(names: str, write: bool) -> int:
    kinds = tuple(filter(None, names.split(","))) or KINDS
    if strangers := set(kinds) - set(KINDS):
        raise SystemExit(f"[exact] no kind {' '.join(sorted(strangers))}; there are {' '.join(KINDS)}")
    if write and set(kinds) != set(KINDS):
        raise SystemExit("[exact] --write needs all kinds: the order comes from an image that has every function where the original has it")
    if write:
        if bare := [unit for unit in sources() if (cc.BASE / f"{unit}.obj").is_file() and not (CLAIMS / f"{unit}.tsv").is_file()]:
            raise SystemExit(f"[exact] --write needs the name of every function of the original, and {len(bare)} units have an object "
                             f"and no claims ({' '.join(bare[:5])}{' ...' if len(bare) > 5 else ''}): `{image.command()} claims UNIT` makes "
                             f"them, `{image.command()} model` the names")
        with timed("choices and checksums"):
            decided = decide()
            for path, rows, head in zip((FOLD, CHECKSUMS), (decided.fold, decided.checksum), (FOLD_HEAD, CHECKSUM_HEAD)):
                tsv.write(path, ["rva", "unit", "name"], rows, head)
        if marks.MARKS.is_file():
            tsv.write(MARKS, ["rva", "unit", "name", "ours", "original"], marks.differing(), MARK_HEAD)
        # On the first run the first link shows which blocks need moving.
        if not ORDER.exists():
            tsv.write(ORDER, ["rva", "unit", "section", "name", "last", "behind", "was"], [], ORDER_HEAD)
    elif not ORDER.is_file():
        raise SystemExit(f"[exact] generate this image's tables first with `{image.command()} link --exact --write`")
    if old := stale():
        print(f"[exact] {len(old)} objects are older than their sources")
    for again in (False, True) if write else (False,):          # a second link only if the first one shows another order than the table
        doubts = Doubts()
        prepare(kinds, doubts)
        if write:                                               # the order of the folder's objects decides which rows it takes
            with timed("the choices that the stock LINK gets wrong"):
                listing = Listing()
                marked = needed(decided.fold, decided.choices, listing)
                tsv.write(FOLD, ["rva", "unit", "name"], marked, FOLD_HEAD)
                if (ahead := in_turn(decided, marked, listing)) or TURNS.is_file():
                    tsv.write(TURNS, ["rva", "unit", "name"], ahead, TURN_HEAD)
            doubts = Doubts()
            prepare(kinds, doubts)
        name_source(FOLDER, old)
        with timed("LINK"):
            code, said = link()
        if code or again or not write:
            break
        with timed("order"):
            laid = Laid(Beside(link_diff.Images(FOLDER)))
            rows, members = order(laid, decided.fold)
            changed = tsv.write(ORDER, ["rva", "unit", "section", "name", "last", "behind", "was"], rows, ORDER_HEAD)
            variables = bss.Variables(laid)
            for line in variables.lines():
                print(f"[exact] {line}")
            if variables.rows or VARIABLES.is_file():
                changed |= tsv.write(VARIABLES, bss.COLUMNS, variables.rows, BSS_HEAD)
            exact_page.write([row | {"names": members[row["unit"], row["section"], row["name"]]} for row in tsv.read(ORDER)],
                             list(tsv.read(MARKS)) if MARKS.is_file() else [], variables)
            if not changed:
                break
    (FOLDER / IMAGE.with_suffix(".log").name).write_text(said + "\n")
    for line in said.splitlines()[:40]:
        print(f"[exact] {line}")
    if not code:
        if set(kinds) == set(KINDS):
            came_true(doubts)
            if write and not doubts.lines:
                marks.write(link_diff.Images(FOLDER))
                if tsv.write(MARKS, ["rva", "unit", "name", "ours", "original"], marks.differing(), MARK_HEAD):
                    print(f"[exact] {MARKS.relative_to(ROOT)} has changed: link once more, and the marks are the original's")
        doubts.show(ADVICE)
        print(f"[exact] {(FOLDER / IMAGE.name).relative_to(ROOT)}; `{image.command()} link-diff --image {FOLDER.relative_to(ROOT)}` compares it")
    return code
