"""homm4.mac.pairs - which function of the Mac program is which of ours.

    orig/mac-2.2/Heroes 4.pef --> program --\
    build/debug/UNIT.obj -------> ours -------+--> rounds --> config/retail/mac-pairs.tsv
    the rows `read` and `not` of it ---------/

Neither program names the pairs, so each round takes what the pairs so far make certain, and `how` keeps which way it was:

    read    somebody read both; no round changes it
    not     somebody read both, and they are two functions; no round pairs them again
    table   the virtual tables of a type hold the function at slots that correspond
    unit    the files are compiled one by one: a stretch of the program is one of our units, its functions stand there in the opposite
            order of the source, and texts, numbers and calls say which is which
    calls   between two calls of a pair whose functions are known, the unknown one there is the unknown one here, in many places alike

A pair that its own calls or its callers contradict is given up again. What stays in doubt has no row.
"""
from __future__ import annotations

import math
import re
import subprocess
from collections import Counter, defaultdict
from functools import cache

from homm4.core import tsv
from homm4.core.project import ROOT
from homm4.mac import ours, tree
from homm4.mac.pef import DATA, Place
from homm4.mac.program import program

PURE = "__purecall"
TABLE = ROOT / "config/retail/mac-pairs.tsv"
NAMES = ROOT / "build/gen/symbol_names.tsv"


def undecorated(names: list[str]) -> dict[str, str]:
    done = subprocess.run(["llvm-undname"], input="\n".join(names) + "\n", capture_output=True, text=True, check=True).stdout.split("\n")
    asked = set(names)
    return {name: text for name, text in zip(done, done[1:]) if name in asked}


def common(text: str) -> str:
    """A type name as both programs would spell it."""
    text = re.sub(r"\b(class|struct|enum|union) ", "", text)
    text = re.sub(r"@unnamed@\w+?@|`anonymous namespace'|\?%C:[^:]*?\.cpp\d+", "anon", text, flags=re.I)
    return re.sub(r"\s", "", text.replace(" const", "const").replace("const ", "const"))


def method(name: str) -> str:
    """The name of a member function without its class."""
    return "~" if name.startswith("??_") else "=0" if name == PURE else name.split("@", 1)[0]


class Pairing:
    def __init__(self) -> None:
        self.there, self.here = program(), ours.source()
        self.known: dict[int, str] = {}         # Mac function -> ours
        self.taken: dict[str, int] = {}
        self.how: dict[int, str] = {}
        self.data: dict[int, str] = {}          # Mac object -> ours
        self.refused: set[tuple[int, str]] = set()
        self.library = {name: self._library(name) for name in set(self.there.glue.values())}
        self.count = Counter(name for function in self.here.functions.values()
                             for name in {event.what for event in function.events if event.kind == "call"})
        self.closures: dict[str, frozenset[str]] = {}
        self.owns: dict[str, frozenset[str]] = {}
        self.rare = Counter()
        for name, function in self.here.functions.items():
            self.rare.update(self.closure(name))
        self.total = len(self.here.functions)

    def _library(self, name: str) -> str:
        if name in tree.SAME:
            return tree.SAME[name]
        return next((other for other in (f"_{name}", f"__{name}") if other in self.here.functions or other == f"_{name}"), name)

    # ------------------------------------------------------------------ tokens
    def closure(self, name: str) -> frozenset[str]:
        """What can stand in the function when a compiler copies its helpers into it."""
        if (found := self.closures.get(name)) is None:
            function, tokens = self.here.functions[name], set()
            for one in [name, *{item.name for item in tree.items(name) if item.name and item.depth < 3}]:
                if (other := self.here.functions.get(one)) and (one == name or tree.expands(one, function.unit)):
                    tokens |= self.own(other)
            found = self.closures[name] = frozenset(tokens)
        return found

    def own(self, function: ours.Function) -> frozenset[str]:
        if (found := self.owns.get(function.name)) is None or function.kind == "init":
            found = self.owns[function.name] = self._own(function)
        return found

    def _own(self, function: ours.Function) -> frozenset[str]:
        return frozenset({f"{event.kind} {event.what}" for event in function.events if event.kind != "import"}
                | {f"number {number}" for number in function.numbers if abs(number) > 9 and number not in (0xCC, -0x33333334)})

    def theirs(self, start: int) -> set[str]:
        """The tokens of a Mac function, with our names as far as they are known."""
        function, found = self.there.functions[start], set()
        for event in function.events:
            if event.kind == "call" and event.what in self.known:
                found.add(f"call {self.known[event.what]}")
            elif event.kind == "import" and event.what not in tree.NOISE:
                found.add(f"call {self.library[event.what]}")
            elif event.kind == "data" and event.what in self.data:
                found.add(f"data {self.data[event.what]}")
            elif event.kind in ("text", "virtual"):
                found.add(f"{event.kind} {event.what}")
        return found | {f"number {number}" for number in function.numbers if abs(number) > 9}

    def weight(self, token: str) -> float:
        return min(6.0, math.log(self.total / (1 + self.rare[token])))

    PART = {"call": 1.0, "data": 0.8, "text": 1.2, "virtual": 0.4, "number": 0.3}

    def alike(self, start: int, name: str) -> float:
        """How well the content fits: above 0 speaks for the pair."""
        if self.there.functions[start].size > tree.room(name):
            return -30.0
        tokens = self.tokens.get(start)
        if tokens is None:
            tokens = self.tokens[start] = self.theirs(start)
        closure, function = self.closure(name), self.here.functions[name]
        score = 0.0
        for token in tokens:
            part = self.PART[token.split(" ", 1)[0]]
            if token in closure:
                score += part * self.weight(token)
            elif token[0] != "n":
                score -= 0.6 * part * (self.weight(token) if token in self.rare else 3.0 if token[0] == "t" else 1.0)
        for token in self.own(function):
            if token not in tokens:
                kind, what = token.split(" ", 1)
                if kind == "text":
                    score -= 0.6 * self.weight(token)
                elif kind == "call" and what in self.taken and not tree.expands(what, function.unit):
                    score -= 0.6 * self.weight(token)
        ratio = math.log(self.there.functions[start].size / max(1, function.size))
        return score - 1.5 * max(0.0, abs(ratio + 0.1) - 0.8)

    # ------------------------------------------------------------------ seeds
    def pair(self, start: int, name: str, how: str) -> None:
        self.known[start], self.taken[name], self.how[start] = name, start, how

    def part(self, start: int) -> None:
        self.taken.pop(self.known.pop(start), None)
        self.how.pop(start, None)

    def shapes(self) -> dict[tuple, list[tuple[list[str], list[int | None]]]]:
        """The virtual tables of the same type and subobject, ours beside the Mac's, sorted by the names of the methods and the length
        there: in each group the slots correspond in the same way.

        They are not simply the same slots. MSVC turns the order of overloads around, and some classes had one virtual function more or
        less, or another order, in the version of the Mac."""
        texts = undecorated(sorted(self.here.tables))
        mine, their, found = defaultdict(list), defaultdict(list), defaultdict(list)
        for name, (offset, entries) in self.here.tables.items():
            if match := re.match(r"const (.*)::`vftable'", texts.get(name, "")):
                mine[common(match[1])].append((offset, name, entries))
        for at, table in self.there.tables().items():
            # a function that overrides one of a second base, too, stands there once more, as a thunk
            once = [entry for slot, entry in enumerate(table.entries) if entry is None or entry not in table.entries[:slot]]
            their[common(table.type)].append((-table.offset, at, once))
        for type_ in mine.keys() & their.keys():
            if len(mine[type_]) == len(their[type_]):
                for (_, name, here), (offset, at, there) in zip(sorted(mine[type_]), sorted(their[type_])):
                    self.data[at] = name
                    found[tuple(method(entry) for entry in here), len(there)].append((here, there, offset == 0))
        return found

    def evidence(self, shapes: dict) -> dict[tuple, list[Counter[int]]]:
        """For each beginning of a row of methods, how well its last one fits each slot of the Mac: a derived class goes on behind the
        slots of its base class, so tables that begin alike speak for one another."""
        found, seen = defaultdict(Counter), set()
        for (names, _), group in shapes.items():
            for here, there, _ in group:
                for i, name in enumerate(here):
                    beginning = names[:i + 1]
                    for j, start in enumerate(there):
                        if (start is None) != (name == PURE):
                            if (beginning, j, start, name) not in seen:
                                seen.add((beginning, j, start, name))
                                found[beginning][j] -= 0.7
                        elif start and name in self.here.functions and (beginning, j, start, name) not in seen:
                            seen.add((beginning, j, start, name))
                            found[beginning][j] += (8.0 if self.known.get(start) == name else
                                                    -4.0 if start in self.known or name in self.taken else
                                                    max(-4.0, min(6.0, self.alike(start, name))))
        return found

    @staticmethod
    def slots(score: list[list[float]], equal: bool) -> dict[int, tuple[int, float]]:
        """For each slot of the Mac (the rows) the one of ours, and how sure that is: in the same order, or in any order if that is
        much better."""
        long, wide, gap = len(score), len(score[0]), -2.0
        for j, row in enumerate(score):
            for i in range(wide):
                row[i] += 1.0 + (2.0 if equal and i == j else 0.0)
        front = [[gap * (i + j) for i in range(wide + 1)] for j in range(long + 1)]
        for j in range(long):
            for i in range(wide):
                front[j + 1][i + 1] = max(front[j][i] + score[j][i], front[j][i + 1] + gap, front[j + 1][i] + gap)
        back = [[gap * (wide - i + long - j) for i in range(wide + 1)] for j in range(long + 1)]
        for j in range(long - 1, -1, -1):
            for i in range(wide - 1, -1, -1):
                back[j][i] = max(back[j + 1][i + 1] + score[j][i], back[j + 1][i] + gap, back[j][i + 1] + gap)
        ordered, j, i = {}, 0, 0
        while j < long and i < wide:
            if abs(back[j][i] - back[j + 1][i + 1] - score[j][i]) < 1e-6:
                through = [front[j][k] + score[j][k] + back[j + 1][k + 1] for k in range(wide) if k != i]
                through += [front[j][k] + gap + back[j + 1][k] for k in range(wide + 1)]
                ordered[j] = i, back[0][0] - max(through)
                j, i = j + 1, i + 1
            elif abs(back[j][i] - back[j + 1][i] - gap) < 1e-6:
                j += 1
            else:
                i += 1
        free, used = {}, set()
        for value, j, i in sorted(((score[j][i], j, i) for j in range(long) for i in range(wide)), reverse=True):
            if value > 1.5 and j not in free and i not in used:
                rival = max([score[j][k] for k in range(wide) if k != i] + [score[k][i] for k in range(long) if k != j] + [0.0])
                free[j] = i, value - rival
                used.add(i)
        total = [sum(score[j][i] for j, (i, _) in found.items()) for found in (ordered, free)]
        return free if total[1] > 1.3 * total[0] + 20 else ordered

    def tables(self) -> int:
        """Pair the functions of the virtual tables. The first table of each class speaks first: the others name the same functions."""
        self.tokens, votes, first = {}, defaultdict(Counter), defaultdict(Counter)
        shapes = self.shapes()
        evidence = self.evidence(shapes)
        for (names, long), group in shapes.items():
            columns = [evidence[names[:i + 1]] for i in range(len(names))]
            slots = self.slots([[columns[i][j] for i in range(len(names))] for j in range(long)], len(names) == long)
            for j, (i, margin) in slots.items():
                if margin >= 2.5:
                    for here, there, is_first in group:
                        if there[j] and here[i] in self.here.functions:
                            votes[there[j]][here[i]] += 1
                            if is_first:
                                first[there[j]][here[i]] += 1
        return self.settle(first, "table", 1, 3) + self.settle(votes, "table", 1, 3)

    # ------------------------------------------------------------------ calls
    def keys(self, start: int) -> tuple[list[str | None], list[int | None]]:
        """The key of each call of a Mac function, or None; and the address where its name is unknown."""
        keys, unknown = [], []
        for event in self.there.functions[start].events:
            if event.kind == "call":
                name = self.known.get(event.what)
                keys.append(f"call {name}" if name else None)
                unknown.append(None if name else event.what)
            elif event.kind == "import" and event.what not in tree.NOISE:
                keys.append(f"call {self.library[event.what]}")
                unknown.append(None)
            elif event.kind == "virtual":
                keys.append(f"virtual {event.what}")
                unknown.append(None)
        return keys, unknown

    def weigh(self, key: str) -> float:
        return 0.4 if key[0] == "v" else 0.3 + 0.35 * min(8.0, math.log(self.total / (1 + self.count[key[5:]])))

    def fit(self, start: int, name: str) -> tuple[float, float]:
        """The weight of its known calls, and the part of it that our tree explains."""
        keys, _ = self.keys(start)
        here = tree.items(name)
        named = [index for index, key in enumerate(keys) if key]
        weights = {keys[index]: self.weigh(keys[index]) for index in named}
        laid = tree.laid(keys, here, weights)
        return sum(weights[keys[index]] for index in named), sum(weights[keys[index]] for index, _ in laid)

    def gaps(self, start: int, name: str) -> list[tuple[list[int], list[tuple[str, float]]]]:
        """Between two known calls: the unknown functions called there, and the ones here that they can be, each with a weight. The
        compilers do not evaluate arguments in the same order, so what stands elsewhere in the function has a small one."""
        keys, unknown = self.keys(start)
        if not any(one is not None and not self.runtime(one) for one in unknown):
            return []
        here, unit, found = tree.items(name), self.here.functions[name].unit, []
        laid = [(-1, -1), *tree.laid(keys, here, {key: self.weigh(key) for key in keys if key}), (len(keys), len(here))]
        weights = [0.0] * len(here)
        for index, item in enumerate(here):
            if item.name in self.here.functions and item.name not in self.taken:
                weights[index] = 0.7 ** item.depth * (1.0 if tree.expands(item.name, unit) else 2.0)
        anywhere: dict[str, float] = {}
        for index, weight in enumerate(weights):
            if weight and 0.08 * weight > anywhere.get(here[index].name, 0.0):
                anywhere[here[index].name] = 0.08 * weight
        for (a, i), (b, j) in zip(laid, laid[1:]):
            asked = [unknown[at] for at in range(a + 1, b) if unknown[at] is not None and not self.runtime(unknown[at])]
            if not asked:
                continue
            offered = dict(anywhere) if len(anywhere) <= 300 else {}
            for index in range(here[i].end if i >= 0 else 0, j):
                if weights[index] and here[index].end <= j:
                    offered[here[index].name] = max(offered.get(here[index].name, 0.0), weights[index])
            if offered and len(offered) * len(asked) <= 6000:
                found.append((asked, list(offered.items())))
        return found

    def runtime(self, start: int) -> bool:
        """Behind the last unit: the compiler's library."""
        return start > self.there.initializers[-1]

    def learn(self, turns: int = 8) -> dict[int, Counter[str]]:
        """How often each unknown Mac function stands for each of ours, by expectation maximization over all gaps, as a translation is
        learned from pairs of sentences: a function that often stands beside another one does not take its place in the end."""
        gaps, prior = [], {}
        for start, name in self.known.items():
            for asked, offered in self.gaps(start, name):
                gaps.append((asked, offered))
                for x in asked:
                    for c, _ in offered:
                        if (x, c) not in prior:
                            prior[x, c] = 1.0 if tree.library(c) else math.exp(max(-7.0, min(4.0, 0.6 * self.alike(x, c))))
        share: dict[tuple[int, str], float] = {}
        for turn in range(turns):
            whole, each = defaultdict(float), defaultdict(float)
            for asked, offered in gaps:
                for x in asked:
                    # what the functions look like leads the first turns; then the places decide
                    scores = [(c, weight * prior[x, c] ** (1.0 if turn < 2 else 0.4) * (share.get((x, c), 0.0) ** 1.5 if turn else 1.0))
                              for c, weight in offered]
                    total = sum(score for _, score in scores) + 1e-4
                    for c, score in scores:
                        if score > 1e-3 * total:
                            each[x, c] += score / total
                            whole[c] += score / total
            share = {pair: number / (whole[pair[1]] + 0.3) for pair, number in each.items()}
        votes: dict[int, Counter[str]] = defaultdict(Counter)
        for (x, c), number in each.items():
            votes[x][c] = number
        return votes

    def settle(self, votes: dict[int, Counter[str]], how: str, least: float, clear_: float) -> int:
        """Take the pairs where each is the best of the other."""
        back = defaultdict(Counter)
        for start, count in votes.items():
            for name, number in count.items():
                back[name][start] += number
        new = 0
        for start, count in votes.items():
            (name, number), *rest = count.most_common(2)
            clear = min(clear_, 1.8) if number > 15 else clear_
            if start in self.known or name in self.taken or (start, name) in self.refused or number < least or rest and rest[0][1] * clear > number:
                continue
            (first, most), *others = back[name].most_common(2)
            if first != start or others and others[0][1] * clear > most:
                continue
            if not tree.library(name) and self.alike(start, name) < -2.5 * math.log(1 + number):
                continue
            self.pair(start, name, how)
            new += 1
        return new

    def round(self, least: float, clear: float) -> int:
        self.tokens: dict[int, set[str]] = {}
        return self.settle(self.learn(), "calls", least, clear)

    # ------------------------------------------------------------------ doubts
    def judged(self) -> tuple[dict[int, tuple[float, float]], dict[str, tuple[int, int]]]:
        """For each pair the weight of its known calls and the part that our tree reaches, in any order; and for each of our functions
        how many known callers call it there, and how many of these reach it here.

        The library is no witness: the two compilers have different ones."""
        fits, uses = {}, {}
        for start, name in self.known.items():
            if tree.library(name):
                continue
            inside = {item.name for item in tree.items(name)}
            whole = part = 0.0
            for called in {key[5:] for key in self.keys(start)[0] if key and key.startswith("call ")}:
                if tree.library(called):
                    continue
                hit = called in inside
                many, hits = uses.get(called, (0, 0))
                uses[called] = many + 1, hits + hit
                weight = self.weigh(f"call {called}")
                whole, part = whole + weight, part + weight * hit
            fits[start] = whole, part
        return fits, uses

    def doubt(self) -> int:
        """Give up the pairs that their own calls or their callers contradict."""
        gone = 0
        for _ in range(6):
            fits, uses = self.judged()
            bad = {start for start, (whole, part) in fits.items() if whole > 2.5 and part < 0.45 * whole}
            bad |= {self.taken[name] for name, (many, hits) in uses.items()
                    if name in self.taken and many - hits >= 2 and hits < (0.7 if self.how[self.taken[name]] == "calls" else 0.5) * many}
            bad |= {start for start, name in self.known.items()
                    if self.how[start] != "table" and not tree.library(name) and self.alike(start, name) < -6}
            firm = {name for name, (many, hits) in uses.items() if hits >= 8 and hits >= 0.9 * many
                    and self.alike(self.taken[name], name) > -10}
            bad = {start for start in bad if self.how[start] != "read" and self.known[start] not in firm}
            if not bad:
                break
            # a wrong pair makes its neighbours look wrong: the worst half first
            order = sorted(bad, key=lambda start: (self.how[start] == "table", fits.get(start, (1, 0))[1] / max(1.0, fits.get(start, (1, 0))[0])))
            for start in order[:max(20, len(order) // 2)]:
                self.refused.add((start, self.known[start]))
                self.part(start)
                gone += 1
            self.tokens = {}
        return gone

    # ------------------------------------------------------------------ units
    def segments(self) -> dict[int, list[int]]:
        found = defaultdict(list)
        for start in sorted(self.there.functions):
            found[self.there.unit(start)].append(start)
        return found

    def by_unit(self) -> dict[str, list[str]]:
        """The functions of each source file, the last one first: so the Mac's compiler wrote them."""
        found = defaultdict(list)
        for name, function in self.here.functions.items():
            if function.kind in ("ordinary", "static"):
                found[function.unit].append(name)
        return {unit: sorted(names, key=lambda name: -self.here.functions[name].place) for unit, names in found.items()}

    def homes(self, segments: dict[int, list[int]], units: dict[str, list[str]]) -> dict[int, Counter[str]]:
        """Which units a segment can be: by its known functions and by what only few units have."""
        owner: dict[str, Counter[str]] = defaultdict(Counter)
        for unit, names in units.items():
            for token in {token for name in names for token in self.closure(name)}:
                owner[token][unit] += 1
        found = {}
        for segment, starts in segments.items():
            count = Counter()
            for start in starts:
                name = self.known.get(start)
                if name in self.here.functions and self.here.functions[name].kind != "inline":
                    count[self.here.functions[name].unit] += 8
                for token in self.tokens.get(start) or self.tokens.setdefault(start, self.theirs(start)):
                    if token in owner and len(owner[token]) <= 5:
                        for unit in owner[token]:
                            count[unit] += self.PART[token.split(" ", 1)[0]] * 3 / len(owner[token])
            found[segment] = count
        return found

    def ordered(self, starts: list[int], names: list[str]) -> tuple[float, list[tuple[int, str, float, float]]]:
        """The best pairs of two rows in the same order: Mac function, ours, its score, and the score of the next best for either."""
        score = []
        for start in starts:
            fixed, row = self.known.get(start), []
            for name in names:
                if fixed == name:
                    row.append(12.0)
                elif fixed is not None or name in self.taken or (start, name) in self.refused:
                    row.append(-9.0)
                else:
                    row.append(self.alike(start, name) + 0.5)
            score.append(row)
        best = [[0.0] * (len(names) + 1) for _ in range(len(starts) + 1)]
        for i in range(len(starts) - 1, -1, -1):
            row, below = best[i], best[i + 1]
            for j in range(len(names) - 1, -1, -1):
                row[j] = max(below[j], row[j + 1], below[j + 1] + score[i][j])
        found, i, j = [], 0, 0
        while i < len(starts) and j < len(names):
            if best[i][j] == best[i + 1][j]:
                i += 1
            elif best[i][j] == best[i][j + 1]:
                j += 1
            else:
                other = max([score[k][j] for k in range(len(starts)) if k != i] + [score[i][k] for k in range(len(names)) if k != j] + [-9.0])
                found.append((starts[i], names[j], score[i][j], score[i][j] - other))
                i, j = i + 1, j + 1
        return best[0][0], found

    def place(self, least: float, clear: float) -> int:
        """Each unit to one segment, and its functions in their order."""
        self.tokens = {}
        segments, units = self.segments(), self.by_unit()
        tried = []
        for segment, count in self.homes(segments, units).items():
            for unit, _ in count.most_common(3):
                if len(segments[segment]) * len(units[unit]) < 400_000:
                    tried.append((*self.ordered(segments[segment], units[unit]), segment, unit))
        self.home: dict[int, str] = {}
        self.placed: dict[int, list[tuple[int, str, float, float]]] = {}
        for value, found, segment, unit in sorted(tried, key=lambda row: -row[0]):
            if segment not in self.home and unit not in self.home.values():
                self.home[segment], self.placed[segment] = unit, found
        new = 0
        for segment, found in self.placed.items():
            for index, (start, name, value, margin) in enumerate(found):
                if start in self.known or name in self.taken:
                    continue
                # between two known neighbours without a gap the order speaks too
                near = sum(self.known.get(found[k][0]) == found[k][1] for k in (index - 1, index + 1) if 0 <= k < len(found))
                if value > least - near and margin > clear - 0.7 * near:
                    self.pair(start, name, "unit")
                    new += 1
        return new


@cache
def addresses() -> dict[str, int]:
    """Our function -> its place in Complete."""
    return {row["name"]: int(row["rva"], 16) for row in tsv.read(NAMES) if row["kind"] == "function"}


def table() -> dict[int, tuple[str, str]]:
    """Mac function -> ours and how that is known. A function that changed its name since then is found by its address."""
    functions, names, found = ours.source().functions, {rva: name for name, rva in addresses().items()}, {}
    for row in tsv.read(TABLE):
        if row["how"] == "not":
            continue
        name = row["name"]
        if name not in functions and row["rva"] != "-":
            name = names.get(int(row["rva"], 16), name)
        if name in functions or row["how"] == "read":
            found[int(row["mac"], 16)] = name, row["how"]
    return found


def refused() -> set[tuple[int, str]]:
    """The pairs that somebody read and found wrong."""
    return {(int(row["mac"], 16), row["name"]) for row in tsv.read(TABLE) if row["how"] == "not"} if TABLE.is_file() else set()


def find() -> Pairing:
    """Every round, from the rows that somebody read and the virtual tables on."""
    pairing = Pairing()
    pairing.refused |= refused()
    for start, (name, how) in table().items() if TABLE.is_file() else ():
        if how == "read":
            pairing.pair(start, name, how)
    for turn in range(10):
        new = sum(pairing.tables() for _ in range(3 if turn == 0 else 1))
        new += pairing.place(*((5, 3) if turn < 2 else (4, 2)))
        new += sum(pairing.round(1.5 if turn < 3 else 0.8, 2.5) for _ in range(2))
        gone = pairing.doubt()
        print(f"[mac] round {turn + 1}: {new:,} new, {gone} given up, {len(pairing.known):,} pairs", flush=True)
        if new < 40:
            break
    return pairing


def write(pairing: Pairing) -> None:
    here = addresses()
    rows = [(start, name, pairing.how[start]) for start, name in pairing.known.items()] + [(*pair, "not") for pair in refused()]
    tsv.write(TABLE, ["mac", "rva", "name", "how"],
              ((f"{start:#x}", hex(here[name]) if name in here and how != "not" else "-", name, how) for start, name, how in sorted(rows)),
              "Functions of the Mac program of 2.2.2 and ours: `homm4 mac pairs --write`, which keeps the rows `read` and `not`.\n"
              "mac: the offset in its code section; rva: in Complete, or - where Complete has only copies; how: see scripts/homm4/mac/pairs.py.")
