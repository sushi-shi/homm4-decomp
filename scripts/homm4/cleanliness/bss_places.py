"""homm4.cleanliness.bss_places - the place in .bss that a name gives to a variable, and the places left for one whose name is wrong.

Without /Yu the compiler sorts the variables of a source by a number that it makes from the name alone:

    .bss of a program       a    b  [ c    d    e  ]  f         [ ]: the unnamed namespace, at the place of its own name
    places by our names    12   90    3   17   200   640        of 1,024 outside it, of 256 inside
                                          ^
    d is right if its name gives 3 to 200. If it gives 230, the name is wrong, and that is the gap for the right one.

A variable has one scope in all programs, so what is left for it is the common part of its gaps. A gap is as good as the names beside
it: a wrong one that stands in order by chance makes it too narrow or moves it.
"""
from __future__ import annotations

import re
from collections import defaultdict
from functools import cache
from itertools import combinations
from typing import NamedTuple

from homm4.core import cpp_tokens, tables, tsv
from homm4.core.project import ROOT, sources

ORDERS = ROOT / "config/retail/bss-order.tsv"
REVIEW = ROOT / "config/reviews/bss-names.tsv"
OUTSIDE, INSIDE = 1024, 256             # the sizes of the two tables of the compiler
#: DATA_AT(0x...) type name; or type name("key" ...); or type name[size];
CLAIM = re.compile(r"DATA_AT\(0x([0-9a-fA-F]+)\)\s*([^;{}=(]*?)\b(\w+)\s*(?:\[[^;{}=(]*\])?\s*(?:;|\((?:\s*\"([^\"]*)\")?)")
PROVEN, KNOWN = 5, 1                    # what a name counts when two of them contradict each other


class Variable(NamedTuple):
    unit: str
    address: int
    name: str
    inside: bool                        # in an unnamed namespace
    type: str
    key: str                            # its text key or the name of its file, "" without one


class Order(NamedTuple):
    program: str
    namespace: int | None               # the place of the unnamed namespace
    variables: tuple[int, ...]


class Scopes(NamedTuple):
    asked: frozenset[int]               # the variables of the longest order
    choices: list[frozenset[int]]       # those of them that can be in the unnamed namespace, by all programs


class Gap(NamedTuple):
    places: frozenset[int]              # what is left: of 1,024, or of 256 in the unnamed namespace
    inside: bool

    def has(self, place_: int) -> bool:
        return (place_ % INSIDE if self.inside else place_) in self.places

    def share(self) -> float:
        """The chance that some name fits."""
        return len(self.places) / (INSIDE if self.inside else OUTSIDE)

    def text(self) -> str:
        if not self.places:
            return "no place left"
        table = f"{INSIDE} in the namespace" if self.inside else f"{OUTSIDE:,}"
        return f"{min(self.places)}-{max(self.places)} of {table}"


def step(number: int, text: str) -> int:
    for letter in text.encode("latin-1"):
        number = ((number >> 4) + 4 * number + letter) & 0xffffffff
    return number


def place(name: str) -> int:
    number = step(0, name)
    return ((number >> 16) ^ (number & 0xffff)) % OUTSIDE


def kind(type_: str) -> str:
    """The type as far as names follow from it: `t_bitmap_group_cache const`."""
    found = re.search(r"t_\w+_cache|t_external_string|std::string|\bchar\b", type_)
    plain = found[0] if found else re.sub(r"\b(extern|static|const|unsigned)\b|[<>*&]", "", type_).strip()
    return plain + (" const" if re.search(r"const\s*$", type_.strip()) else "")


@cache
def variables(unit: str) -> dict[int, Variable]:
    """The variables that the source defines outside of functions, by their claims. Not those with `= 0`: these stand in the order of
    their definitions."""
    text = sources()[unit].path.read_text(encoding="latin-1")
    tokens = [token for token in cpp_tokens.tokens(text) if token.kind not in ("space", "comment")]
    found, opened = {}, []                                              # opened: for each open brace, whether it is an unnamed namespace
    for at, token in enumerate(tokens):
        if token.text == "{":
            opened.append(tokens[at - 1].text == "namespace")
        elif token.text == "}" and opened:
            opened.pop()
        elif token.text == "DATA_AT" and all(opened) and (
                match := CLAIM.match(text, token.start)):
            address, type_, name, key = match.groups()
            found[int(address, 16)] = Variable(unit, int(address, 16), name, bool(opened), kind(type_), key or "")
    return found


@cache
def proven() -> set[str]:
    """The variables of the debug build."""
    return {match[1] for row in tsv.read(tables.SYMBOLS / "variables.tsv") if (match := re.match(r"_?\?(\w+)@", row["name"]))}


@cache
def orders() -> dict[str, list[Order]]:
    found = defaultdict(list)
    for row in tsv.read(ORDERS):
        found[row["unit"]].append(Order(row["program"], None if row["namespace"] == "-" else int(row["namespace"]),
                                        tuple(int(at, 16) for at in row["variables"].split())))
    return found


@cache
def reviewed() -> set[tuple[str, str]]:
    """The names of config/reviews/bss-names.tsv: wrong ones, and ours that were chosen because they fit. They say nothing of the others."""
    return {(row["unit"], row["name"]) for row in tsv.read(REVIEW)}


def losses(line: list[tuple[int, int]]) -> list[int]:
    """For each (place, weight) how much weight must go so that it stays and the rest is in order. 0: it is in the best row."""
    before = [weight for _, weight in line]                             # the best row that ends here, and the best that begins here
    behind = before[:]
    for at, (here, weight) in enumerate(line):
        before[at] += max((before[i] for i in range(at) if line[i][0] <= here), default=0)
    for at in reversed(range(len(line))):
        behind[at] += max((behind[i] for i in range(at + 1, len(line)) if line[i][0] >= line[at][0]), default=0)
    through = [before[at] + behind[at] - weight for at, (_, weight) in enumerate(line)]
    return [max(through) - weight for weight in through]


def certain(line: list[tuple[int, int]]) -> set[int]:
    """The items that stand in order with all others, but for those that cost at least two others."""
    lost = losses(line)
    return {at for at, (here, _) in enumerate(line) if lost[at] == 0
            and all(lost[i] > 1 for i, (there, _) in enumerate(line) if i < at and there > here or i > at and there < here)}


@cache
def scopes(unit: str) -> Scopes:
    """Which variables can be in the unnamed namespace, by all programs and without a name.

        1.0    a b [ x y z ] c d        x and c change places: one of them is inside, because within a scope the order is the same
        1.1    a b c [ x y z ] d        everywhere and only the namespace moves. And it is one stretch in every program.

    What the debug build says of its variables has to hold, too. No choice at all: that, or a pair of variables, is wrong."""
    own = variables(unit)
    lines = [line for order in orders().get(unit, []) if len(line := [at for at in order.variables if at in own]) > 1]
    longest = max(lines, key=len, default=[])
    asked = frozenset(longest)
    behind = [set(combinations(line, 2)) for line in lines]
    moved = {pair for pairs in behind for pair in pairs if asked.issuperset(pair) and any(pair[::-1] in turned for turned in behind)}
    known = {at: own[at].inside for at in longest if own[at].name in proven()}
    found = []
    for start, stop in [(0, 0), *combinations(range(len(longest) + 1), 2)]:
        inside = frozenset(longest[start:stop])
        if (all((one in inside) != (other in inside) for one, other in moved)
                and all((at in inside) == there for at, there in known.items())
                and all(is_stretch([at in inside for at in line if at in asked]) for line in lines)):
            found.append(inside)
    return Scopes(asked, found)


@cache
def scope(one: Variable) -> bool | None:
    """Whether it is proven inside the unnamed namespace or proven outside of it. None: neither."""
    asked, choices = scopes(one.unit)
    said = {one.address in inside for inside in choices}
    return said.pop() if len(said) == 1 and one.address in asked else None


def is_stretch(line: list[bool]) -> bool:
    return True not in line or all(line[line.index(True):len(line) - line[::-1].index(True)])


@cache
def rows(unit: str) -> list[tuple[Order, list[Variable]]]:
    """The variables in the order of each program; a proven scope counts more than that of our source."""
    own = {at: one if scope(one) is None else one._replace(inside=scope(one)) for at, one in variables(unit).items()}
    return [(order, [own[at] for at in order.variables if at in own]) for order in orders().get(unit, [])]


def block(line: list[Variable]) -> range:
    """Where the unnamed namespace stands: the stretch with the most of its variables and the fewest others."""
    best, total, start = (0, range(0)), 0, 0
    for at, one in enumerate(line):
        if total <= 0:
            total, start = 0, at
        total += 1 if one.inside else -1
        if total > best[0]:
            best = total, range(start, at + 1)
    return best[1]


def anchors(unit: str, without: frozenset[int] = frozenset()) -> set[int]:
    """The variables whose names are certain: in every program they stand in order with the others. `without`: they are not asked."""
    left = {one.address for one in variables(unit).values() if (unit, one.name) not in reviewed() and one.address not in without}
    for order, line in rows(unit):
        stretch = block(line)
        for inside in (False, True):
            here = [(one.address, place(one.name) % (INSIDE if inside else OUTSIDE), PROVEN if one.name in proven() else KNOWN)
                    for at, one in enumerate(line) if one.inside == inside == (at in stretch) and one.address in left]
            if not inside and stretch and order.namespace is not None:
                here.insert(sum(at < stretch.start for at, one in enumerate(line) if one.address in {row[0] for row in here}),
                            (0, order.namespace, PROVEN))
            kept = {here[at][0] for at in certain([(there, weight) for _, there, weight in here])}
            left -= {one.address for one in line if one.inside == inside and one.address not in kept}
    return left


def between(line: list[tuple[int, int]], at: int, size: int) -> frozenset[int]:
    """The places between the neighbours of an item: line has (item, place)."""
    low = max((here for item, here in line if item < at), default=0)
    high = min((here for item, here in line if item > at), default=size - 1)
    return frozenset(range(low, high + 1))


def gaps(unit: str, without: frozenset[int] = frozenset()) -> dict[int, Gap]:
    """What the other names leave to each variable that stands in the table of orders. The scope is the proven one, else that of our
    source, unless our name or no name at all fits there; then it is the other one."""
    sure, own = anchors(unit, without), variables(unit)
    left = {side: defaultdict(lambda size=size: frozenset(range(size))) for side, size in ((False, OUTSIDE), (True, INSIDE))}
    for order, line in rows(unit):
        for at, one in enumerate(line):
            others = [other for other in line if other is not one]      # `at` is now the place where the variable would come in
            stretch = block(others)
            outer = [(item + .5 if item >= at else item - .5, place(other.name)) for item, other in enumerate(others)
                     if not other.inside and other.address in sure]
            inner = [(item + .5 if item >= at else item - .5, place(other.name) % INSIDE) for item, other in enumerate(others)
                     if other.inside and other.address in sure]
            if stretch and order.namespace is not None:
                outer.append(((stretch.start + stretch.stop) / 2, order.namespace))
            if stretch.start < at < stretch.stop:
                left[False][one.address] = frozenset()
            left[False][one.address] &= between(outer, at, OUTSIDE)
            near = stretch.start <= at <= stretch.stop if stretch else one.inside
            left[True][one.address] &= between(inner, at, INSIDE) if near else frozenset()
    found = {}
    for address in left[False]:
        sure_scope, here = scope(own[address]), place(own[address].name)
        inside = own[address].inside if sure_scope is None else sure_scope
        mine, other = (Gap(left[side][address], side) for side in (inside, not inside))
        changes = sure_scope is None and (not mine.places or other.has(here) and not mine.has(here))
        found[address] = other if changes else mine
    return found


def in_order(unit: str, places: dict[int, int]) -> bool:
    """Whether these places of several variables stand in order among each other, too."""
    for _, line in rows(unit):
        for inside in (False, True):
            here = [places[one.address] % (INSIDE if inside else OUTSIDE) for one in line if one.address in places and one.inside == inside]
            if here != sorted(here):
                return False
    return True
