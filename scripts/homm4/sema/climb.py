"""homm4 sema forms FUNCTION --climb - looks for the form of October 2002 by itself.

    the text --> every single change (homm4.sema.changes), all in one compile --> the distances of 2002 that each settles
       ^                                                                                    |
       |                    the nearest texts <-- one change for each open distance, joined <-+
       +--------------------------+

A distance is the way from one call to the next. Those of one function are nearly independent, so changes that settle different ones are tried
together. The search ends with a text that is equal to 2002, or when nothing comes nearer. What it finds is compiled once more in the place of the
function, for 2002 and then for Complete: a copy behind the function has other neighbours. A form with the right bytes is no proof of the words:
ask whether somebody would have written it. A call that we do not know, and two changes that only fit together, it does not find.
"""
from __future__ import annotations

import difflib
import itertools
import re
from dataclasses import replace

from homm4.sema import forms, shape
from homm4.sema.changes import changes

#: The number of a distance -> the bytes and the calls that 2002 has there more than the form. Empty: equal.
Distances = dict[int, tuple[int, int]]
#: So many texts are joined from the changes for the single distances.
JOINED = 260
#: So many lines of copies go into one compile, and so many copies. `#line` takes no number above 32767.
LINES, COPIES, FIRST = 30000, 300, 1000


def distances(ours: shape.Compiled, there: shape.Shape, unit: str, below: bool = False) -> Distances:
    """`below`: a copy stands far behind line 128, but the function may have stood in front of it in 2002."""
    row = shape.Row(unit, ours, there)
    if row.verdict == shape.EQUAL:
        return {}
    ends, starts = [*(at for at, _ in ours.calls), ours.size], [0, *(at for at, _ in ours.calls)]
    here = [(end - start, name) for start, end, name in zip(starts, ends, [*(name for _, name in ours.calls), ""])]
    # The size in the map is rounded up to 16 bytes, so the last distance is any of several.
    rest = there.sizes[-1] - ([0, *there.calls][-1])
    if 0 <= rest - here[-1][0] < len(there.sizes):
        rest = here[-1][0]
    theirs = [*(end - start for start, end in zip([0, *there.calls], there.calls)), rest]
    found = {}
    for at, count, other, others in shape.aligned(here, theirs):
        more = sum(theirs[other:other + others]) - sum(length for length, _ in here[at:at + count])
        renumbered = here[at][1] == "__assert" and (ours.renumbers(ends[at], more) or below and more == -3)
        if count != others or more and not renumbered:
            found[other] = more, others - count
    return found


def cost(open_: Distances) -> int:
    return sum(abs(more) + 40 * abs(calls) for more, calls in open_.values()) + bool(open_)


def shown(open_: Distances) -> str:
    return ", ".join(f"{more:+d}" + (f" and {calls:+d} calls" if calls else "") for more, calls in open_.values())


class Search:
    """What each text of the function gives. None: it does not compile."""

    def __init__(self, one: forms.Target):
        self.one = one
        self.known: dict[str, Distances | None] = {}
        self.copies = one.copyable
        self.measure([one.text])
        if self.copies and self.known[one.text] != self.in_place(one.text):
            self.copies = False
            self.known = {one.text: self.in_place(one.text)}

    def in_place(self, text: str) -> Distances | None:
        object_ = forms.compiled(self.one.unit, forms.in_place(self.one, text), True)
        if isinstance(object_, str):
            return None
        found = {function.name: function for function in shape.compiled(object_)}
        name, there = forms.of_2002(self.one, list(found))
        return distances(found[name], there, self.one.unit)

    def measure(self, texts: list[str]) -> None:
        left = [text for text in dict.fromkeys(texts) if text not in self.known]
        if not self.copies:
            self.known |= {text: self.in_place(text) for text in left}
            return
        size = max(1, min(COPIES, LINES // (max((text.count("\n") for text in left), default=0) + 1)))
        queue = [left[at:at + size] for at in range(0, len(left), size)]
        while queue:
            part = queue.pop()
            wrong = self.together(part)
            if wrong is None and len(part) > 1:
                queue += [part[:len(part) // 2], part[len(part) // 2:]]
            elif wrong is None:
                self.known[part[0]] = None
            elif wrong:
                self.known |= {part[number]: None for number in wrong}
                queue.append([text for number, text in enumerate(part) if number not in wrong])

    def together(self, texts: list[str]) -> set[int] | None:
        """Measure the texts in one compile, or say which of them are wrong. None: something is, and no line says which."""
        if not texts:
            return set()
        lines = [FIRST, *itertools.accumulate((text.count("\n") + 1 for text in texts), initial=FIRST)][1:]
        object_ = forms.compiled(self.one.unit, forms.with_copies(self.one, texts, lines[:-1]), True, all_errors=True)
        if isinstance(object_, str):
            errors = {int(line) for line in re.findall(r"\((\d+)\) : (?:fatal )?error", object_)}
            wrong = {number for number, (first, last) in enumerate(itertools.pairwise(lines)) if any(first <= line < last for line in errors)}
            return wrong or None
        found = {function.name: function for function in shape.compiled(object_)}
        name, there = forms.of_2002(self.one, [name for name in found if f"{self.one.word}__" not in name])
        copies = {int(match[1]): function for key, function in found.items() if (match := re.search(rf"\b{self.one.word}__(\d+)@", key))}
        below = self.one.first < 128 + shape.FEW
        self.known |= {text: distances(replace(copies[number], name=name), there, self.one.unit, below) if number in copies else None
                       for number, text in enumerate(texts, 1)}
        return set()


def joined(base: str, texts: list[str]) -> str | None:
    """The changes of several texts in one, if they stand apart."""
    lines = base.splitlines(keepends=True)
    parts = []
    for text in texts:
        other = text.splitlines(keepends=True)
        parts += [(first, last, other[start:end]) for tag, first, last, start, end in
                  difflib.SequenceMatcher(None, lines, other, autojunk=False).get_opcodes() if tag != "equal"]
    result, at = [], 0
    for first, last, new in sorted(parts, key=lambda part: part[:2]):
        if first < at:
            return None
        result += lines[at:first] + new
        at = last
    return "".join(result + lines[at:])


def mixed(found: list[tuple[str, str, str]], count: int) -> list[tuple[str, str]]:
    """So many (name, text) of (name, text, rule), of as many rules as there are, those that need a name of ours last."""
    by_rule: dict[str, list[tuple[str, str]]] = {}
    for name, text, rule in sorted(found, key=lambda each: ("value_" in each[1]) + 2 * ("unsigned char value_" in each[1])):
        by_rule.setdefault(rule, []).append((name, text))
    return [each for row in itertools.zip_longest(*by_rule.values()) for each in row if each][:count]


def climb(one: forms.Target, rounds: int, width: int) -> dict[str, str]:
    """Name -> text of the forms that are equal to 2002; prints how it came there."""
    search = Search(one)
    now = search.known[one.text]
    if now is None:
        forms.die(f"{one.title}: does not compile in a copy of its own")
    if not now:
        return {"now": one.text}
    print(f"  now: {shown(now)}", flush=True)
    front, seen = [("now", one.text)], {one.text}
    for number in range(1, rounds + 1):
        nearer: dict[str, str] = {}
        for way, base in front:
            open_ = search.known[base] or {}
            found = changes(base, any(calls for _, calls in open_.values()))
            search.measure([form.text for form in found.values()])
            settles: dict[int, list[tuple[str, str, str]]] = {}
            compiled = 0
            for name, form in found.items():
                there = search.known[form.text]
                if there is None:
                    continue
                compiled += 1
                if cost(there) < cost(open_):
                    nearer.setdefault(form.text, f"{way} | {name}")
                if all(open_.get(at) == more for at, more in there.items()):
                    for at in open_.keys() - there.keys():
                        settles.setdefault(at, []).append((name, form.text, form.rule))
            print(f"  round {number}, from {cost(open_)}: {compiled} changes; so many settle one distance alone: "
                  + (", ".join(f"{open_[at][0]:+d}: {len(each)}" for at, each in sorted(settles.items())) or "none"), flush=True)
            if len(settles) > 1:
                each = 12 if len(settles) == 2 else 7 if len(settles) == 3 else 4
                together = {}
                for pick in itertools.islice(itertools.product(*(mixed(row, each) for row in settles.values())), JOINED):
                    if text := joined(base, [text for _, text in pick]):
                        together[text] = f"{way} | {' + '.join(name for name, _ in pick)}"
                search.measure(list(together))
                for text, name in together.items():
                    if (there := search.known[text]) is not None and cost(there) < cost(open_):
                        nearer.setdefault(text, name)
        equal = {name: text for text, name in nearer.items() if not search.known[text]}
        if equal:
            return dict(sorted(equal.items(), key=lambda item: item[1].count("value_")))
        # One text for each set of open distances, the nearest first.
        best: dict[str, tuple[str, str]] = {}
        for text, name in sorted(nearer.items(), key=lambda item: cost(search.known[item[0]] or {})):
            best.setdefault(str(search.known[text]), (name, text))
        front = [(name, text) for name, text in best.values() if text not in seen][:width]
        if not front:
            break
        seen |= {text for _, text in front}
        for name, text in front[:3]:
            print(f"    {cost(search.known[text] or {})}: {name}: {shown(search.known[text] or {})}", flush=True)
    return {}
