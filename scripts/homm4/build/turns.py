"""homm4.build.turns - equal functions that lead to equal functions, and which of them LINK makes one.

`jmp a` and `jmp b` are equal once LINK has made one function of `a` and `b`. LINK goes twice through the list that it sorted
(homm4.build.chosen), from the shortest function to the longest. Each function that is left takes in the later ones that have its
bytes and lead to the same places at that moment. So a chain of such functions becomes one step by step, and the order in the list
says how far it gets:

    the list                  f: jmp d   g: jmp e   d: jmp a   e: jmp b   a   b        f and g are compared before d takes in e
    after the first round     f          g          d          e          a = b
    after the second round    f          g          d = e                 a = b

    the list                  d: jmp a   e: jmp b   f: jmp d   g: jmp e   a   b
    after the second round    d = e                 f = g                 a = b

That order is chance like every choice among equal functions, but a mark on one of them cannot give it. Where the image would have
other groups than the original, `first` finds the functions that have to stand in front of their equals, and in which order.
"""
from __future__ import annotations

from collections import Counter, defaultdict
from collections.abc import Hashable, Iterable, Mapping
from functools import cache
from typing import Protocol

ROUNDS = 2                                      # of LINK 6.00.8447 through its list

Key = tuple[str, str]


class Function(Protocol):
    length: tuple[int, int]                     # by what LINK sorts: bytes and relocations
    own: tuple                                  # what must agree with another one
    refers: tuple[tuple[int, str, str], ...]    # (offset, and the key of what stands there)


Functions = Mapping[Key, Function]


class Merging:
    """What has become one so far."""

    def __init__(self, functions: Functions):
        self.functions, self.into = functions, {}

    def left(self, key: Key) -> Key:
        """The function that this one has become."""
        while key in self.into:
            key = self.into[key]
        return key

    def leads_to(self, key: Key) -> tuple:
        return tuple((offset, self.left((scope, name))) for offset, scope, name in self.functions[key].refers)

    def equals(self, key: Key, others: Iterable[Key]) -> list[Key]:
        """Those of the others, which have the same bytes, that lead to the same places now."""
        here = self.leads_to(key)
        return [other for other in others if other not in self.into and self.leads_to(other) == here]


def merge(order: list[Key], functions: Functions) -> Merging:
    """What LINK does with a list in this order."""
    state, lots, at = Merging(functions), defaultdict(list), {}
    for key in order:
        lot = lots[functions[key].own]
        at[key] = len(lot)
        lot.append(key)
    for _ in range(ROUNDS):
        for key in order:
            lot = lots[functions[key].own]
            if key not in state.into and at[key] + 1 < len(lot):
                state.into |= dict.fromkeys(state.equals(key, lot[at[key] + 1:]), key)
    return state


def groups(functions: Functions) -> dict[Key, int]:
    """The number of a group for each function: all that would be one after enough rounds."""
    def numbered(values: Iterable[tuple[Key, Hashable]]) -> dict[Key, int]:
        numbers: dict[Hashable, int] = {}
        return {key: numbers.setdefault(value, len(numbers)) for key, value in values}

    found = numbered((key, one.own) for key, one in functions.items())
    while True:
        finer = numbered((key, (found[key], *((offset, found.get((scope, name), (scope, name))) for offset, scope, name in one.refers)))
                         for key, one in functions.items())
        if max(finer.values(), default=0) == max(found.values(), default=0):
            return found
        found = finer


def differ(state: Merging, order: list[Key], there: Mapping[Key, int]) -> set[Key]:
    """The functions that are one here and several in the original, or the other way round. `there`: their places in it."""
    here, back = defaultdict(set), defaultdict(set)
    for key in order:
        if key in there:
            here[state.left(key)].add(there[key])
            back[there[key]].add(state.left(key))
    return {key for key in order if key in there and (len(here[state.left(key)]) > 1 or len(back[there[key]]) > 1)}


class Plan:
    """The search for one set of functions that hang together. `settled`: those of them that lead to no other group. They are one after
    the first round, in whatever order LINK meets them."""

    def __init__(self, order: list[Key], functions: Functions, there: Mapping[Key, int], kept: Mapping[int, Key], settled: Mapping[Key, Key]):
        self.order, self.functions, self.there, self.kept, self.settled = order, functions, there, kept, settled

    def right(self, front: list[Key]) -> bool:
        """Whether the original's groups come out when these stand in front, each group with the copy that the original kept."""
        order = in_front(front, self.order, self.functions)
        state = merge(order, self.functions)
        return not differ(state, order, self.there) and all(
            self.kept.get(self.there.get(key), into) == into for key in state.into.keys() - self.settled.keys() for into in [state.left(key)])

    def full(self) -> list[Key] | None:
        """An order for all of them: the next one is always a function whose equals of this moment are those of the original. One that
        stays alone goes first, since it changes nothing for the others."""
        alone = Counter(self.there.get(key, key) for key in self.order)
        state, left, front = Merging(self.functions), [key for key in self.order if key not in self.settled], []
        state.into |= {key: first for key, first in self.settled.items() if key != first}
        while left:
            for key in sorted(left, key=lambda key: alone[self.there.get(key, key)] > 1):
                same = [other for other in left if other != key and self.functions[other].own == self.functions[key].own]
                now = set(state.equals(key, same))
                due = {other for other in same if key in self.there and self.there.get(other) == self.there[key]}
                if now == due and (not due or self.kept.get(self.there[key], key) == key):
                    front.append(key)
                    state.into |= dict.fromkeys(now, key)
                    left = [other for other in left if other != key and other not in now]
                    break
            else:
                return None
        return front

    def shortest(self) -> list[Key] | None:
        """As few as possible of them that still give the original's groups."""
        front = self.full()
        if front is None or not self.right(front):
            return None
        for key in list(front):
            fewer = [other for other in front if other != key]
            front = fewer if self.right(fewer) else front
        return front


def in_front(front: list[Key], order: list[Key], functions: Functions) -> list[Key]:
    """The list when these stand in front of the others of their length."""
    ahead = set(front)
    return sorted(front + [key for key in order if key not in ahead], key=lambda key: functions[key].length)


def first(order: list[Key], functions: Functions, there: Mapping[Key, int], kept: Mapping[int, Key]) -> list[Key] | None:
    """The functions that have to stand in front of their equals, in this order; None if no order gives the original's groups. `kept`:
    by the place in the original, the copy that has to take in the others."""
    wrong = differ(merge(order, functions), order, there)
    if not wrong:
        return []
    group, members = groups(functions), defaultdict(list)
    for key in order:
        members[group[key]].append(key)

    @cache
    def below(number: int) -> frozenset[Key]:
        """The functions of other groups that this group leads to."""
        return frozenset((scope, name) for key in members[number] for _, scope, name in functions[key].refers
                         if (scope, name) in group and len(members[group[scope, name]]) > 1)

    together, open_ = set(), list(wrong)
    while open_:
        if (key := open_.pop()) not in together:
            together.add(key)
            open_ += [*members[group[key]], *below(group[key])]
    settled = {key: members[group[key]][0] for key in together if not below(group[key])}
    front = Plan([key for key in order if key in together], {key: functions[key] for key in together}, there, kept, settled).shortest()
    # Nothing that leads to them may have become wrong.
    return None if front is None or differ(merge(in_front(front, order, functions), functions), order, there) else front
