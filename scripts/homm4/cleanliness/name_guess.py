"""homm4.cleanliness.name_guess - names for the variables whose names of ours cannot be right.

  homm4 name-guess UNIT...             the variables that do not stand where their names put them, with the likeliest names that fit
  homm4 name-guess UNIT NAME...        these variables, right or wrong; a name that the source does not have is tried for all of them
  homm4 name-guess --group [UNIT...]   one form of name for several variables at once, like k_text_<key> or k_caravan_<key>
  homm4 name-guess --control           how often the search finds a name that the debug build has
  homm4 name-guess --control --group   how many groups it finds when all places are turned, so that no name can be right

    config/retail/bss-order.tsv --+--> the gap of each variable (bss_places) --+--> names that fit it, by their chance (name_model)
    names in our source ----------+                                            +--> forms that fit several gaps, by what chance would give

A window of 20 places lets every fiftieth name through. So a name that fits is no proof, and a list has the right one near its head
only as often as the control says. A group is another matter: one form that fits five gaps does not come by chance. The figure in front
of it says how many such groups chance would give in the whole search; 0.01 is good, 1 is nothing. Names that differ only at their end
(_1, _2, _3) stand beside each other under every form: together they count as one.
"""
from __future__ import annotations

import argparse
import math
import random
import re
import time
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from itertools import combinations, product
from typing import NamedTuple

from homm4.cleanliness import bss_places, name_model
from homm4.cleanliness.bss_places import INSIDE, OUTSIDE, Gap, Variable, place, step
from homm4.cleanliness.name_model import Model, cut, parts, words
from homm4.core import tables
from homm4.core.project import sources

SHOWN = 12                              # names for each variable
MOST = 500_000                          # names to try for one variable
SECONDS = 25.0
JOBS = 6
RUNS = 6                                # of the control for groups
LEVELS = (1, .1, .01, .001)
WINDOWS = (1024, 256, 104, 28, 20, 12, 8, 6)
SAMPLES = 24                            # windows of each size around a hidden name
GROUP_PREFIXES = {"texts": ("k_text_", "k_"), "others": ("k_", "g_")}
ENDINGS = ("text", "title", "message", "button", "buttons", "bitmaps", "cursor", "icon", "icons", "name", "string", "label", "help",
           "format", "caption", "bitmap", "set", "layout", "dialog", "keyword")
VOCABULARY = 2500
HIT = .6                                # the share of a group that a form has to fit


@cache
def model(hidden: str = "") -> Model:
    return Model(hidden)


# ---- one variable

class Found(NamedTuple):
    names: list[tuple[float, str]]      # chance (its logarithm) and name, the likeliest first
    tried: int
    ahead: list[int]                    # for each place, how many names are likelier than the hidden one
    reached: bool                       # whether the hidden one was among those tried


def search(one: Variable, gap: Gap | None, text: str = "", hidden: str = "") -> Found:
    """The likeliest names that fit the gap: the floor goes down until enough names were tried."""
    model.cache_clear() if hidden else None
    of, known = model(hidden), name_model.subject(one, text)
    if not known.key:                                       # no key: the words of our name say what somebody found it to be
        known = known._replace(text=known.text or tuple(cut(one.name)[1]))
    start, floor = time.monotonic(), -13.0
    aim = of.chance(known, hidden) if hidden else 0.0
    while True:
        names, ahead = [], [0] * OUTSIDE

        def emit(name: str, chance: float) -> None:
            at = place(name)
            if gap is None or gap.has(at):
                names.append((chance, name))
            if hidden and chance > aim:
                ahead[at] += 1

        tried = of.names(known, floor, MOST * 4, emit)
        if tried > MOST / 3 or time.monotonic() - start > SECONDS / 3:
            return Found(sorted(names, reverse=True)[:SHOWN], tried, ahead, bool(hidden) and aim >= floor)
        floor -= 1.5 if tried < MOST / 20 else .8


def verdict(one: Variable, gap: Gap) -> str:
    if gap.inside != one.inside and bss_places.scope(one) is not None:
        return f"two programs prove it {'inside' if gap.inside else 'outside of'} the unnamed namespace"
    if not gap.places:
        return "no place left: a name beside it is wrong"
    if gap.inside != one.inside:
        return f"it belongs {'into the unnamed namespace' if gap.inside else 'outside of the unnamed namespace'}"
    return "fits" if gap.has(place(one.name)) else "does not fit"


def look(work: tuple[Variable, Gap, str]) -> Found:
    return search(*work)


def show(units: list[str], names: list[str], text: str) -> None:
    own = {address: one for unit in units for address, one in bss_places.variables(unit).items()}
    gaps = {address: gap for unit in units for address, gap in sorted(bss_places.gaps(unit).items())}
    wanted = set(names) & {one.name for one in own.values()}
    tries = [name for name in names if name not in wanted]
    for name in tries:
        for address, gap in gaps.items():
            if own[address].name in wanted or not wanted and gap.has(place(name)):
                print(f"{name}, {place(name)} or {place(name) % INSIDE} in the namespace: "
                      f"{'fits' if gap.has(place(name)) else 'does not fit'} {own[address].unit} {own[address].name}, {gap.text()}")
    if tries:
        return
    for unit in units:
        asked, choices = bss_places.scopes(unit)
        ours = frozenset(at for at in asked if own[at].inside)
        if not choices:
            print(f"{unit}: no choice of scopes agrees with all programs and with 2002, so a pair of variables is wrong")
        elif ours not in choices:
            near = min((inside ^ ours for inside in choices), key=len)
            print(f"{unit}: our scopes do not agree with all programs. One of {len(choices)} choices that do, the nearest, "
                  f"changes {', '.join(own[at].name for at in near)}")
    todo = [address for address, gap in gaps.items() if own[address].name in wanted or not wanted and verdict(own[address], gap) != "fits"]
    with ProcessPoolExecutor(min(JOBS, len(todo) or 1)) as pool:
        for address, found in zip(todo, pool.map(look, [(own[address], gaps[address], text) for address in todo])):
            one, gap = own[address], gaps[address]
            print(f"{one.unit} {address:#x} {one.name} {one.key or '-'}: {gap.text()}, {verdict(one, gap)}")
            print(f"    {', '.join(name for _, name in found.names) or 'nothing'}  [{found.tried:,} tried]", flush=True)
    print(f"{len(gaps)} variables in the table of orders, {sum(verdict(own[at], gap) == 'fits' for at, gap in gaps.items())} fit")


# ---- a group

class Group(NamedTuple):
    unit: str
    title: str
    members: tuple[int, ...]


class Hit(NamedTuple):
    expected: float                     # groups like this by chance in the whole search
    run: int                            # 0: at their own places, else turned
    group: Group
    form: str
    names: dict[int, str]
    missed: list[str]


def groups(unit: str) -> list[Group]:
    """The variables of the unit that can have names of one form: read by one function, or with a part of the key in common."""
    found = defaultdict(set)
    for address, one in bss_places.variables(unit).items():
        if not one.key or address not in placed(unit):
            continue
        split, kind = parts(one.key), "texts" if "string" in one.type else "others"
        for reader in name_model.readers(unit, one.name)[:1]:
            found[f"{kind} of {reader}"].add(address)
        found[f"{kind} {'_'.join(split[0])}.*"].add(address)
        found[f"{kind} {split[0][0]}_*"].add(address)
        found[f"{kind} *.{'_'.join(split[-1])}"].add(address)
    return [Group(unit, title, tuple(sorted(members))) for title, members in sorted(found.items()) if 2 <= len(members) <= 40]


@cache
def placed(unit: str) -> frozenset[int]:
    return frozenset(address for order in bss_places.orders().get(unit, []) for address in order.variables)


def cuts(one: Variable) -> dict[str, tuple[str, ...]]:
    """The parts of the key that a name can repeat."""
    split, known = parts(one.key), name_model.subject(one)
    key, whole, unit = known.key, tuple(word for part in split for word in part), tuple(words(one.unit))
    found = {"<key>": key, "<whole key>": whole}
    if len(split) > 1:
        found["<last part first>"] = (*split[-1], *(word for part in split[:-1] for word in part))
        found["<first part>"], found["<last part>"] = tuple(split[0]), tuple(split[-1])
        found["<table>_<key>"] = known.table + key
    for less in (1, 2, 3):
        found[f"<key without its first {less}>"], found[f"<key without its last {less}>"] = key[less:], key[:-less]
    found["<key without the unit>"] = tuple(word for word in key if word not in unit)
    found["<unit>_<key>"], found["<key>_<unit>"] = unit + key, key + unit
    seen, result = set(), {}
    for title, said in found.items():
        if said and said not in seen:
            seen.add(said)
            result[title] = said
    return result


@cache
def vocabulary() -> list[str]:
    count = Counter(word for name in name_model.identifiers() for word in cut(name)[1])
    return [word for word, _ in count.most_common(VOCABULARY) if re.fullmatch(r"[a-z][a-z0-9]*", word)]


@cache
def heads(prefixes: tuple[str, ...]) -> list[tuple[str, str, int]]:
    """Prefix, word and the number that the compiler has made of both up to here."""
    return [(prefix, word, step(step(0, prefix), word + "_")) for word in vocabulary() for prefix in prefixes]


class Places(NamedTuple):
    """The gaps of a group, each without what the names of the group say."""
    unit: str
    members: list[int]
    gaps: list[Gap]

    def in_order(self, places: dict[int, int]) -> bool:
        """places: number of the member -> place"""
        return bss_places.in_order(self.unit, {self.members[at]: there for at, there in places.items()})

    def turned(self, by: int) -> Places:
        return self._replace(gaps=[gap._replace(places=frozenset((at + by) % (INSIDE if gap.inside else OUTSIDE) for at in gap.places))
                                   for gap in self.gaps])

    def by_chance(self, names: dict[int, str]) -> float:
        """How often names like these fit, wherever the first one of each series stands, and stand in order among each other."""
        series, share, draw = defaultdict(list), 1.0, random.Random(1)
        for at, name in names.items():
            series[stem(name)].append((self.gaps[at], place(name)))
        for some in series.values():
            share *= max(sum(all(gap.has((there + by) % OUTSIDE) for gap, there in some) for by in range(OUTSIDE)), 1) / OUTSIDE
        choice = [(at, sorted(self.gaps[at].places)) for at in {stem(name): at for at, name in names.items()}.values()]
        good = sum(self.in_order({at: draw.choice(places) for at, places in choice}) for _ in range(500))
        return share * max(good, .5) / 500


def stem(name: str) -> str:
    """Two names with one stem have places near each other: a character moves the place by 4 for each one behind it, times 4."""
    return re.sub(r"\d+$", "", name) if name[-1].isdigit() else name[:-3]


@cache
def places_of(group: Group) -> Places:
    own, gaps = bss_places.variables(group.unit), bss_places.gaps(group.unit, frozenset(group.members))
    members = [address for address in group.members if gaps[address].places and gaps[address].inside == own[address].inside]
    return Places(group.unit, members, [gaps[address] for address in members])


def survey(work: tuple[Group, tuple[int, ...], int]) -> list[Hit]:
    """The forms that fit this group: at its own places, and at turned ones, where none can be right."""
    group, turns, searched = work
    own, members = bss_places.variables(group.unit), places_of(group).members
    runs = [places_of(group), *map(places_of(group).turned, turns)]
    fits = [[sum(run.gaps[at].has(there) << bit for bit, run in enumerate(runs)) for there in range(OUTSIDE)] for at in range(len(members))]
    said = [cuts(own[address]) for address in members]
    prefixes = GROUP_PREFIXES[group.title.partition(" ")[0]]
    titles = list(dict.fromkeys(title for cut_ in said for title in cut_))
    found: list[Hit] = []

    def test(form: str, tries: float, numbers: list[tuple[int, int]], name) -> None:
        """numbers: (number of the member, number of its whole name). Few forms come further than the first lines."""
        need, bits = max(2, math.ceil(HIT * len(numbers))), []
        for left, (at, number) in zip(range(len(numbers) - 1, -1, -1), numbers):
            bits.append(fits[at][((number >> 16) ^ (number & 0xffff)) % OUTSIDE])
            if sum(map(bool, bits)) + left < need:
                return
        for bit, run in enumerate(runs):
            hits = [item for item, mask in zip(numbers, bits) if mask >> bit & 1]
            if len(hits) < need:
                continue
            ways = math.comb(len(numbers), len(hits)) * tries * searched
            if (ways * math.prod(run.gaps[at].share() for at, _ in hits) > 100 * LEVELS[0]
                    or not run.in_order({at: ((number >> 16) ^ (number & 0xffff)) % OUTSIDE for at, number in hits})):
                continue
            there = {at: name(at) for at, _ in hits}
            expected = ways * run.by_chance(there)
            if expected <= LEVELS[0]:
                found.append(Hit(expected, bit, group, form, {members[at]: whole for at, whole in there.items()},
                                 [name(at) for at, _ in numbers if at not in there]))

    for title in titles:
        keys = {at: "_".join(cut_[title]) for at, cut_ in enumerate(said) if title in cut_}
        if len(keys) < 2 or len(set(keys.values())) < len(keys):
            continue
        plain = len(prefixes) * (2 if title in ("<key>", "<whole key>") else len(titles))        # how many forms are as plain as this
        for prefix, ending in product(prefixes, ("", *ENDINGS)):
            tail = f"_{ending}" if ending else ""
            test(f"{prefix}{title}{tail}", plain * (1 + len(ENDINGS) * bool(ending)),
                 [(at, step(0, prefix + key + tail)) for at, key in keys.items()],
                 lambda at, keys=keys, prefix=prefix, tail=tail: prefix + keys[at] + tail)
        begun = {(prefix, at): step(0, f"{prefix}{key}_") for prefix in prefixes for at, key in keys.items()}
        for rank, (prefix, word, head) in enumerate(heads(prefixes)):
            tries = 2 * len(titles) * (rank + 30 * len(prefixes))
            test(f"{prefix}{word}_{title}", tries, [(at, step(head, key)) for at, key in keys.items()],
                 lambda at, keys=keys, prefix=prefix, word=word: f"{prefix}{word}_{keys[at]}")
            test(f"{prefix}{title}_{word}", tries, [(at, step(begun[prefix, at], word)) for at in keys],
                 lambda at, keys=keys, prefix=prefix, word=word: f"{prefix}{keys[at]}_{word}")
    return found


def best(hits: list[Hit]) -> list[Hit]:
    """A form found in several groups counts once: for each unit and variable the least likely by chance."""
    used, kept = set(), []
    for hit in sorted(hits, key=lambda hit: hit.expected):
        mine = {(hit.run, address) for address in hit.names}
        if not mine & used:
            used |= mine
            kept.append(hit)
    return kept


def show_groups(units: list[str], control: bool) -> None:
    every, draw = [group for unit in units for group in groups(unit) if len(places_of(group).members) > 1], random.Random(26)
    far = [by for by in range(OUTSIDE) if 100 < by < OUTSIDE - 100 and 60 < by % INSIDE < INSIDE - 60]
    turns = tuple(draw.sample(far, RUNS)) if control else ()
    work = [(group, turns, len(every)) for group in every]
    with ProcessPoolExecutor(JOBS) as pool:
        hits = best([hit for found in pool.map(survey, work, chunksize=2) for hit in found])
    if control:
        print(f"{len(every)} groups; the places turned by {', '.join(map(str, turns))}\n")
        print(f"| Expected by chance at most | At their own places | Turned, {RUNS} runs |")
        print("|---:|---:|:---|")
        for level in LEVELS:
            count = Counter(hit.run for hit in hits if hit.expected <= level)
            print(f"| {level:g} | {count[0]} | {', '.join(str(count[run]) for run in range(1, RUNS + 1))} |")
        same = [all(bss_places.variables(hit.group.unit)[address].name == name for address, name in hit.names.items())
                for hit in hits if hit.run == 0 and hit.expected <= LEVELS[1]]
        print(f"\n{sum(same)} of the {len(same)} groups with at most {LEVELS[1]:g} have the names that stand in the source.")
        return
    told = 0
    for hit in hits:
        own, gaps = bss_places.variables(hit.group.unit), bss_places.gaps(hit.group.unit)
        new = {address: name for address, name in hit.names.items() if own[address].name != name}
        if any(verdict(own[address], gaps[address]) != "fits" for address in new):
            told += 1
            print(f"{hit.expected:.0e} {hit.group.unit} [{hit.group.title}] {hit.form}: {len(hit.names)} fit, {len(hit.missed)} do not")
            print("\n".join([f"    {own[address].name} -> {name}" for address, name in new.items()]
                            + [f"    not: {', '.join(hit.missed)}"] * bool(hit.missed)))
    print(f"{len(every)} groups: {told or 'no'} new form{'' if told == 1 else 's'}, {len(hits) - told} for names that fit already")


# ---- the control for one variable

def plain(one: Variable) -> set[str]:
    """What anybody would try first: the parts of the key, all or some, with the usual beginnings and ends."""
    split, found = parts(one.key), set()
    for first, last in combinations(range(len(split) + 1), 2):
        for order in (split[first:last], split[first:last][::-1]):
            said = "_".join(word for part in order for word in part)
            found |= {prefix + said + tail for prefix in name_model.PREFIXES for tail in ("", "_button", "_bitmaps", "_cursor")}
    return found


def hide(one: Variable) -> tuple[str, list[int], bool]:
    found = search(one, None, hidden=one.name)
    return one.name, found.ahead, found.reached


def show_control() -> None:
    known = {one.name: one for unit in tables.game_units() for one in bss_places.variables(unit).values()
             if one.key and one.name in bss_places.proven() and not one.inside and cut(one.name)[0]}
    with ProcessPoolExecutor(JOBS) as pool:
        ranks = {name: (ahead, reached) for name, ahead, reached in pool.map(hide, known.values(), chunksize=2)}
    others = [name for name, one in known.items() if name not in plain(one)]
    print(f"{len(known)} names of the debug build, each hidden from the search; {len(others)} do not simply repeat the key. "
          f"{sum(not reached for _, reached in ranks.values())} are never reached: they have a word that the game has nowhere else.\n")
    print(f"| Places left of 1,024 | All {len(known)}: first, first ten | The {len(others)}: first, first ten |\n|---:|:---|:---|")
    draw = random.Random(5)
    for size in WINDOWS:
        line = []
        for chosen in (list(known), others):
            places = []
            for name in chosen:
                ahead, reached = ranks[name]
                for _ in range(SAMPLES if size < OUTSIDE else 1):
                    start = place(name) - draw.randrange(size)
                    places.append(1 + sum(ahead[at % OUTSIDE] for at in range(start, start + size)) if reached else math.inf)
            line.append(", ".join(f"{sum(rank <= first for rank in places) / len(places):.0%}" for first in (1, 10)))
        print(f"| {size:,} | {' | '.join(line)} |")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 name-guess", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("what", nargs="*", help="units, and names in them")
    parser.add_argument("--words", default="", metavar="TEXT", help="the English text of the variable: its words are tried, too")
    parser.add_argument("--group", action="store_true", help="look for one form for several variables")
    parser.add_argument("--control", action="store_true", help="measure the search itself")
    args = parser.parse_args(argv)
    units = [one for one in args.what if one in sources()]
    names = [one for one in args.what if one not in sources()]
    if args.group:
        show_groups(units or sorted(set(bss_places.orders()) & set(sources())), args.control)
    elif args.control:
        show_control()
    elif not units:
        parser.error("name a unit")
    elif lacking := [unit for unit in units if unit not in bss_places.orders()]:
        raise SystemExit(f"[name-guess] config/retail/bss-order.tsv has no order of the variables of {', '.join(lacking)}")
    else:
        show(units, names, args.words)
    return 0
