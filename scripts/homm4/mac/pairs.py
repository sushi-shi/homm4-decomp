"""homm4.mac.pairs - which function of the Mac program is which of ours."""
from __future__ import annotations

import math
import re
import subprocess
from collections import Counter, defaultdict

from homm4.mac import ours, tree
from homm4.mac.pef import DATA, Place
from homm4.mac.program import program


def undecorated(names: list[str]) -> dict[str, str]:
    done = subprocess.run(["llvm-undname"], input="\n".join(names) + "\n", capture_output=True, text=True, check=True).stdout.split("\n")
    asked = set(names)
    return {name: text for name, text in zip(done, done[1:]) if name in asked}


def common(text: str) -> str:
    """A type name as both programs would spell it."""
    text = re.sub(r"\b(class|struct|enum|union) ", "", text)
    text = re.sub(r"@unnamed@\w+?@|`anonymous namespace'|\?%C:[^:]*?\.cpp\d+", "anon", text, flags=re.I)
    return re.sub(r"\s", "", text.replace(" const", "const").replace("const ", "const"))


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

    def seeds(self) -> dict[int, Counter[str]]:
        """What the virtual tables say: tables with the same type and offset name their functions in the same order."""
        texts = undecorated(sorted(self.here.tables))
        mine, votes = defaultdict(list), defaultdict(Counter)
        for name, (offset, entries) in self.here.tables.items():
            if found := re.match(r"const (.*)::`vftable'", texts.get(name, "")):
                mine[common(found[1])].append((offset, name, entries))
        their = defaultdict(list)
        for at, table in self.there.tables().items():
            their[common(table.type)].append((-table.offset, at))
        pointers = self.there.pef.pointers
        for type_ in mine.keys() & their.keys():
            if len(mine[type_]) != len(their[type_]):
                continue
            for (offset, name, entries), (shift, at) in zip(sorted(mine[type_]), sorted(their[type_])):
                self.data[at] = name
                for index, entry in enumerate(entries):
                    place = pointers.get(at + 8 + 4 * index)
                    if not isinstance(place, Place) or place.section != DATA:
                        continue
                    start = self.there.vector(place.offset)
                    if start is not None and entry in self.here.functions:
                        votes[start][entry] += 1
        return votes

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
        """Between two known calls: the unknown functions called there, and the ones here that they can be, each with a weight."""
        keys, unknown = self.keys(start)
        if not any(unknown):
            return []
        here, unit, found = tree.items(name), self.here.functions[name].unit, []
        laid = [(-1, -1), *tree.laid(keys, here, {key: self.weigh(key) for key in keys if key}), (len(keys), len(here))]
        for (a, i), (b, j) in zip(laid, laid[1:]):
            asked = [unknown[at] for at in range(a + 1, b) if unknown[at] is not None]
            if not asked:
                continue
            offered: dict[str, float] = {}
            for item in here[here[i].end if i >= 0 else 0:j]:
                if item.name in self.here.functions and item.name not in self.taken and item.end <= j:
                    weight = 0.7 ** item.depth * (1.0 if tree.expands(item.name, unit) else 2.0)
                    offered[item.name] = max(offered.get(item.name, 0.0), weight)
            if offered and len(offered) * len(asked) <= 6000:
                found.append((asked, list(offered.items())))
        return found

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
                            prior[x, c] = 1.0 if tree.LIBRARY.search(c) else math.exp(max(-7.0, min(4.0, 0.6 * self.alike(x, c))))
        share: dict[tuple[int, str], float] = {}
        for turn in range(turns):
            whole, each = defaultdict(float), defaultdict(float)
            for asked, offered in gaps:
                for x in asked:
                    scores = [(c, weight * prior[x, c] * (share.get((x, c), 0.0) if turn else 1.0)) for c, weight in offered]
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

    def settle(self, votes: dict[int, Counter[str]], how: str, least: float, clear: float) -> int:
        """Take the pairs where each is the best of the other."""
        back = defaultdict(Counter)
        for start, count in votes.items():
            for name, number in count.items():
                back[name][start] += number
        new = 0
        for start, count in votes.items():
            (name, number), *rest = count.most_common(2)
            if start in self.known or name in self.taken or (start, name) in self.refused or number < least or rest and rest[0][1] * clear > number:
                continue
            (first, most), *others = back[name].most_common(2)
            if first != start or others and others[0][1] * clear > most:
                continue
            if not tree.LIBRARY.search(name) and self.alike(start, name) < -1.5 * math.log(1 + number):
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
            if tree.LIBRARY.search(name):
                continue
            inside = {item.name for item in tree.items(name)}
            whole = part = 0.0
            for called in {key[5:] for key in self.keys(start)[0] if key and key.startswith("call ")}:
                if tree.LIBRARY.search(called):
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
                    if name in self.taken and many - hits >= 2 and hits < 0.5 * many}
            bad |= {start for start, name in self.known.items()
                    if self.how[start] != "table" and not tree.LIBRARY.search(name) and self.alike(start, name) < -6}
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
                if name and self.here.functions[name].kind != "inline":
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
