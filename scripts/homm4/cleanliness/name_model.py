"""homm4.cleanliness.name_model - the names that a variable can have, the likeliest first, learnt from the names that the debug build has.

    prefix   k_text_   by the type, and by what the other names of the unit have
    word     no        each word comes from one of these places, and how often from which one is learnt from the proven names:
    word     gold        key       the next word of its text key, a later one, an earlier one, the name of the table, a form of one
    end                  type      a word that other variables of the type have
                         use       a word of the functions that read it, or of the unit
                         text      a word of the English text, if somebody gives it
                         pair      the word that follows the last one elsewhere in the game
                         any       a word of the variables, or of the game

The chance of a name is the product. It says which names to try first; that one of them is right only its place in .bss can say.
"""
from __future__ import annotations

import math
import re
from collections import Counter, defaultdict
from collections.abc import Callable
from functools import cache
from typing import NamedTuple

from homm4.cleanliness import bss_places
from homm4.cleanliness.bss_places import Variable
from homm4.core import tables, tsv
from homm4.core.project import sources

PREFIXES = ("k_text_", "k_", "g_text_", "g_", "k_str_", "s_")
PLACES = ("next", "later", "back", "table", "form", "text", "type", "use", "pair", "variable", "any")
SMALL = ("variable", "any")             # they have every word, so they are asked for one word at a time
#: What the first part of a key says when it is no table of texts: `button.end_turn`.
KINDS = {"icons", "button", "dialog", "control", "cursor", "menu", "icon"}
FILLERS = set("the a an of to is are be will has have your you this that in on for with and or by from at it".split())
ROUNDS = 12                             # of learning; the weights stand still long before
LONGEST = 5                             # words


def words(text: str) -> list[str]:
    return [word for word in text.lower().split("_") if word]


def cut(name: str) -> tuple[str, list[str]]:
    """k_text_no_gold -> k_text_, [no, gold]"""
    for prefix in PREFIXES:
        if name.startswith(prefix) and len(name) > len(prefix):
            return prefix, words(name[len(prefix):])
    return "", words(name)


def parts(key: str) -> list[list[str]]:
    """town_ship_built.misc -> [town, ship, built], [misc]"""
    return [words(re.sub(r"[ /-]", "_", part)) for part in key.split(".") if part]


@cache
def text_tables() -> set[str]:
    """The tables of texts: `misc` in `town_ship_built.misc`. A table is the last part of several keys."""
    last = Counter(one.key.lower().rpartition(".")[2] for unit in tables.game_units() for one in bss_places.variables(unit).values()
                   if "." in one.key and "string" in one.type)
    return {name for name, count in last.items() if count > 2}


@cache
def readers(unit: str, name: str) -> tuple[str, ...]:
    """The functions of the unit that read the variable, the one that does it most first."""
    found, now = Counter(), ""
    for line in sources()[unit].path.read_text(encoding="latin-1").split("\n"):
        if line[:1].isalpha() or line[:1] == "_":
            if (match := re.search(r"([\w:~]+)\(", line)) and not re.match(r"(VA|DATA_AT|VA_\w+|PROFILE)\(|extern|typedef", line):
                now = match[1]
        elif line[:1] == "\t" and re.search(rf"\b{name}\b", line):
            found[now] += 1
    return tuple(reader for reader, _ in found.most_common())


class Subject(NamedTuple):
    """What is known of a variable besides its name."""
    unit: str
    type: str
    key: tuple[str, ...]                # the words of its key without the table
    table: tuple[str, ...]
    text: tuple[str, ...]               # words of the English text that the key does not have
    use: tuple[str, ...]


def subject(one: Variable, text: str = "") -> Subject:
    split, table = parts(one.key), []
    if len(split) > 1:
        first, last = one.key.lower().partition(".")[0], one.key.lower().rpartition(".")[2]
        if "string" in one.type:
            table = split[-1] if last in text_tables() or first not in text_tables() else split[0]
        elif first in KINDS:
            table = split[0]
    key = tuple(word for part in split if part is not table for word in part)
    said = re.findall(r"[a-z0-9]+", text.lower().replace("'", ""))
    found = dict.fromkeys(word for word in said if word not in FILLERS and word not in key)
    use = Counter(word for reader in readers(one.unit, one.name) for word in set(words(re.sub(r"\bt_|::|~", "_", reader))))
    use.update(words(one.unit))
    return Subject(one.unit, one.type, key, tuple(table), tuple(found)[:14], tuple(word for word in use if len(word) > 1))


@cache
def identifiers() -> dict[str, bool]:
    """Every name of the game that a witness has -> whether it is a variable."""
    found: dict[str, bool] = {}
    pattern = re.compile(r"(?<![A-Za-z0-9_%\\.])[A-Z?$_0-9]{0,4}?((?:t_|k_|g_|s_|m_)?[a-z][a-z0-9]*(?:_[a-z0-9]+)*)(?=@|$)")
    decorated = [row["name"] for row in tsv.read(tables.SYMBOLS / "functions.tsv")
                 if row["tier"] in "AB" and row["kind"] != "library" and "@std@@" not in row["name"][:60]]
    decorated += [row["name"][4:].lstrip("?ABUVW") for row in tsv.read(tables.SYMBOLS / "data.tsv")
                  if row["name"].startswith(("??_7", "??_R0"))]
    for name in decorated:
        found.update({word: False for word in pattern.findall(name) if len(word) > 2 and word not in found})
    for row in tsv.read(tables.SYMBOLS / "variables.tsv"):
        if match := re.match(r"\?+(?:_[A-Z0-9])?(\w+?)@|_?(\w+)$", row["name"]):
            if re.fullmatch(r"[a-z][a-z0-9_]+", match[1] or match[2]):
                found[match[1] or match[2]] = True
        else:                                                           # the condition of an assert
            found.update({word: False for word in re.findall(r"[a-z][a-z0-9_]{2,}", row["name"]) if word not in found})
    return found


@cache
def examples() -> tuple[list[tuple[Subject, str]], list[tuple[Subject, str]]]:
    """The variables with a key whose names the debug build has, and those whose names only stand at their places."""
    known, fitting = [], []
    for unit in tables.game_units():
        certain = bss_places.anchors(unit) if unit in bss_places.orders() else set()
        for one in bss_places.variables(unit).values():
            if not one.key or not cut(one.name)[0]:
                continue
            if one.name in bss_places.proven() and not one.inside:
                known.append((subject(one), one.name))
            elif one.address in certain:
                fitting.append((subject(one), one.name))
    return known, fitting


class Model:
    def __init__(self, hidden: str = "") -> None:
        """hidden: a name that the model must not know, to see whether it finds it."""
        known, fitting = examples()
        self.known = [(one, name) for one, name in known if name != hidden]
        fitting = [(one, name) for one, name in fitting if name != hidden]
        self.count = {place: Counter() for place in SMALL}
        self.pairs: dict[str, Counter] = defaultdict(Counter)
        for name, variable in {**identifiers(), **{name: True for _, name in fitting}}.items():
            if name != hidden:
                self.learn(cut(name)[1] if variable else words(re.sub(r"^[tkgsm]_", "", name)), variable)
        self.total = {place: count.total() for place, count in self.count.items()}
        self.forms = defaultdict(list)
        for word in self.count["any"]:
            self.forms[word[:4]].append(word)
        self.prefixes: dict[object, Counter] = defaultdict(Counter)
        self.typed: dict[str, Counter] = defaultdict(Counter)
        self.goes, self.ends = Counter(), Counter()
        for one, name in self.known + fitting:
            self.prefixes[one.unit, one.type][cut(name)[0]] += 1
        for one, name in self.known:
            prefix, said = cut(name)
            self.prefixes[one.type][prefix] += 1
            self.typed[one.type].update(said)
            for length in range(1, len(said) + 1):
                (self.ends if length == len(said) else self.goes)[min(length, 4), self.complete(one, said[:length])] += 1
        self.weights = [dict.fromkeys(PLACES, 1 / len(PLACES)) for _ in range(2)]                      # of the first word, of the others
        for _ in range(ROUNDS):
            self.weights = self.better()

    def learn(self, said: list[str], variable: bool) -> None:
        self.count["any"].update(said)
        if variable:
            self.count["variable"].update(said)
        for left, right in zip(said, said[1:]):
            self.pairs[left][right] += 2 if variable else 1

    @staticmethod
    def complete(one: Subject, said: list[str]) -> bool:
        return not one.key or one.key[-1] in said

    def offers(self, one: Subject, said: list[str]) -> dict[str, dict[str, float]]:
        """Place -> word -> chance, for the word behind the ones already said. `variable` and `any` are not in it."""
        def even(found) -> dict[str, float]:
            found = [word for word in dict.fromkeys(found) if word not in said]
            return {word: 1 / len(found) for word in found}

        at = 0 if not said else one.key.index(said[-1]) + 1 if said[-1] in one.key else None
        follows = {one.key[at]: 1.0} if at is not None and at < len(one.key) and one.key[at] not in said else {}
        table = [word for word in one.table if word not in said]
        akin = [word for base in one.key + one.table if len(base) > 3 for word in self.forms[base[:4]]
                if word not in one.key + one.table and abs(len(word) - len(base)) < 5]
        return {"next": follows, "later": even(one.key[(at or 0) + len(follows):]), "back": even(one.key[:at or 0]),
                "table": {word: (.7 if word == table[0] else .3 / (len(table) - 1)) for word in table}, "form": even(akin),
                "text": even(one.text), "use": even(one.use),
                "type": {word: share for word, share in self.parts(one.type, False).items() if word not in said},
                "pair": {word: share for word, share in self.parts(said[-1], True).items() if word not in said} if said else {}}

    @cache
    def parts(self, of: str, pair: bool) -> dict[str, float]:
        """The words behind a word, or those of the names of a type, each with its share."""
        count = (self.pairs if pair else self.typed).get(of, Counter())
        total = count.total()
        return {word: number / total for word, number in count.items()}

    def shares(self, first: bool, offers: dict[str, dict[str, float]]) -> dict[str, float]:
        """The weights of the places that have something to offer."""
        weights = self.weights[0 if first else 1]
        there = {place: weights[place] for place in PLACES if place in SMALL or offers[place]}
        total = sum(there.values())
        return {place: weight / total for place, weight in there.items()}

    def rare(self, place: str, word: str) -> float:
        """The share of a word among the words of the variables, or of the game; there a new word has a little, too."""
        new = .05 if place == "any" else 0
        return (self.count[place][word] + new) / (self.total[place] + new * len(self.count["any"]))

    def better(self) -> list[dict[str, float]]:
        """The weights with which the proven names would be likelier; each name counts as if the model did not know it."""
        taken = [Counter(), Counter()]
        for one, name in self.known:
            said: list[str] = []
            for word in cut(name)[1]:
                offers, given = self.offers(one, said), {}
                typed, pair = self.typed[one.type], self.pairs[said[-1]] if said else Counter()
                for place, weight in self.shares(not said, offers).items():
                    if place in SMALL:
                        share = max(0, self.count[place][word] - 1) / self.total[place]
                    elif place == "type":
                        share = max(0, typed[word] - 1) / max(1, typed.total())
                    elif place == "pair":
                        share = max(0, pair[word] - 2) / max(1, pair.total())
                    else:
                        share = offers[place].get(word, 0)
                    given[place] = weight * share
                total = sum(given.values())
                for place, share in given.items():
                    taken[min(len(said), 1)][place] += share / total if total else 0
                said.append(word)
        return [{place: (count[place] + .1) / (count.total() + .1 * len(PLACES)) for place in PLACES} for count in taken]

    def prefix(self, one: Subject) -> dict[str, float]:
        unit, type_ = self.prefixes[one.unit, one.type], self.prefixes[one.type]
        every = Counter()
        for owner, count in self.prefixes.items():
            if isinstance(owner, str):
                every.update(count)
        plain = {prefix: (every[prefix] + .2) / (every.total() + .2 * len(PREFIXES)) for prefix in PREFIXES}
        typed = {prefix: (type_[prefix] + 2 * plain[prefix]) / (type_.total() + 2) for prefix in PREFIXES}
        return {prefix: (unit[prefix] + 2 * typed[prefix]) / (unit.total() + 2) for prefix in PREFIXES}

    def stops(self, length: int, complete: bool) -> float:
        """The chance to end here, by the number of words and by whether the last word of the key has been said."""
        at = min(length, 4), complete
        return 1.0 if length > LONGEST else (self.ends[at] + .5) / (self.ends[at] + self.goes[at] + 1)

    def chance(self, one: Subject, name: str) -> float:
        """The logarithm; -99 for a name with a word that nothing offers."""
        prefix, all_ = cut(name)
        result = math.log(self.prefix(one).get(prefix, 1e-9))
        for at, word in enumerate(all_):
            offers = self.offers(one, all_[:at])
            share = sum(weight * (self.rare(place, word) if place in SMALL else offers[place].get(word, 0))
                        for place, weight in self.shares(not at, offers).items())
            if share <= 0:
                return -99.0
            result += math.log(share) + (math.log(1 - self.stops(at, self.complete(one, all_[:at]))) if at else 0)
        return result + math.log(self.stops(len(all_), self.complete(one, all_)))

    @cache
    def usual(self) -> list[tuple[str, float, float]]:
        """All words, the frequent ones first, with their shares among the variables and in the game."""
        found = [(word, self.rare("variable", word), self.rare("any", word)) for word in self.count["any"]]
        return sorted(found, key=lambda row: -3 * row[1] - row[2])

    def names(self, one: Subject, floor: float, most: int, emit: Callable[[str, float], None]) -> int:
        """Hands on every name whose chance is above the floor, with its chance, but no more than `most`. Returns how many there were."""
        shares, count = {word: (left, right) for word, left, right in self.usual()}, 0

        def go(start: str, said: list[str], chance: float) -> None:
            nonlocal count
            offers = self.offers(one, said)
            weights, offered = self.shares(not said, offers), defaultdict(float)
            for place, weight in weights.items():
                if place not in SMALL:
                    for word, share in offers[place].items():
                        offered[word] += weight * share
            variable, any_ = weights["variable"], weights["any"]
            least, found = math.exp(floor - chance), []
            for word, share in offered.items():
                left, right = shares.get(word) or (0, self.rare("any", word))
                if (whole := share + variable * left + any_ * right) >= least:
                    found.append((word, whole))
            for word, left, right in self.usual():
                if 3 * left + right < .3 * least / max(variable, any_):
                    break
                if variable * left + any_ * right >= least and word not in offered and word not in said:
                    found.append((word, variable * left + any_ * right))
            for word, share in found:
                here, so_far = [*said, word], chance + math.log(share)
                stop = self.stops(len(here), self.complete(one, here))
                if so_far + math.log(stop) >= floor:
                    count += 1
                    emit(start + word, so_far + math.log(stop))
                if count > most:
                    return
                if len(here) < LONGEST and so_far + math.log(max(1e-12, 1 - stop)) >= floor:
                    go(f"{start}{word}_", here, so_far + math.log(max(1e-12, 1 - stop)))

        for prefix, share in self.prefix(one).items():
            if math.log(share) >= floor:
                go(prefix, [], math.log(share))
        return count

    def __hash__(self) -> int:
        return id(self)
