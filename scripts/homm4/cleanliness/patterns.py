"""homm4.cleanliness.patterns - the body of a helper as a pattern, and the places in another tree where it could stand.

A helper's body gives several forms, because who writes it out by hand does not return: `if (a < b) return a; return b;` is also
`a < b ? a : b`, `if (a < b) x = a; else x = b;` and `if (a < b) b = a;`. In a form the object, the parameters and the locals are
placeholders, `["$", name]`; `["$", "*"]` stands for anything.
"""
from __future__ import annotations

from collections import defaultdict
from collections.abc import Iterator
from dataclasses import dataclass, field

from homm4.cleanliness.trees import TRUTH, bare, negate

BOTH_WAYS = {"+", "*", "&", "|", "^", "==", "!="}
WRITES = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--", "post++", "post--"}
JUMPS = {"return", "break", "continue", "goto"}
NAMED = {".", "call", "ctor", "g", "fn"}
WEIGHT = {**dict.fromkeys(NAMED, 2.0), "{}": 0, "nz": 0, "$": 0, "this": 0, "decl": 0, "return": 0, "s": 2.0, "l": 0, "p": 0}


def weight(node: list) -> float:
    """How much there is that could differ."""
    kind, attribute, _, *children = node
    own = WEIGHT.get(kind, 1.0)
    if kind in ("*", "&") and len(children) == 1:
        own = 0
    if kind in ("i", "f", "b"):
        own = 0.5 if attribute in ("0", "1", "-1", "0.0", "1.0", "true", "false") else 2.0 if len(attribute) > 2 else 1.0
    return own + sum(map(weight, children))


def last(name: str) -> str:
    """The name without its class and its template arguments."""
    return name.rpartition("::")[2].partition("{")[0]


def names(node: list, found: set[str] | None = None) -> set[str]:
    found = set() if found is None else found
    if node[0] in NAMED:
        found.add(last(node[1]))
    for child in node[3:]:
        names(child, found)
    return found


def open_places(node: list, member: bool = True) -> list:
    """The tree with placeholders."""
    kind, attribute, line, *children = node
    if kind == "*" and len(children) == 1 and children[0][0] == "this":
        return ["$", "S", line]
    if kind == "this":
        return ["&", "", line, ["$", "S", line]]
    if kind in ("p", "l"):
        return ["$", kind.upper() + attribute, line]
    return [kind, "L" + attribute if kind == "decl" else attribute, line, *map(open_places, children)]


def is_open(node: list) -> bool:
    return node[0] == "$" and node[1] != "*" or any(map(is_open, node[3:]))


def repeats(node: list, seen: dict | None = None) -> int:
    """How often a placeholder comes again: each is something that must be the same in two places."""
    seen = {} if seen is None else seen
    again = 0
    if node[0] == "$" and node[1] != "*":
        again = 1 if node[1] in seen else 0
        seen[node[1]] = True
    return again + sum(repeats(child, seen) for child in node[3:])


# forms of one body ----------------------------------------------------------------------------------------------------------------

@dataclass
class Pattern:
    owner: object           # the helper
    form: str               # value, assigned, statements, loop, reads
    trees: list[list]       # one expression, or statements that follow each other
    reference: bool = False                                     # it returns one, not to a constant
    constructor: bool = False
    weight: float = 0
    names: set[str] = field(default_factory=set)
    calls: set[str] = field(default_factory=set)                # its own name: an overload that hands on to another

    def __post_init__(self):
        both = ["{}", "", 0, *self.trees]
        self.weight, self.names = weight(both) + 0.5 * repeats(both), names(both)


def returned(block: list) -> list | None:
    """The value, when a block does nothing but return one."""
    return block[3][3] if len(block) == 4 and block[3][0] == "return" and len(block[3]) == 4 else None


def has_return(node: list) -> bool:
    return node[0] == "return" or any(map(has_return, node[3:]))


def anything(node: list) -> list:
    """The tree with `anything` for each block that ends in a return."""
    if node[0] == "return":
        return ["$", "*", node[2]]
    if node[0] == "{}" and len(node) > 3 and node[-1][0] == "return":
        return ["$", "*", node[2]]
    return [*node[:3], *map(anything, node[3:])]


def assign(target: list, value: list) -> list:
    return ["{}", "", 0, ["=", "", 0, target, value]]


def chosen(guards: list[tuple[list, list]], tail: list) -> Iterator[tuple[str, list[list]]]:
    """`if (c) return a; ... return z;` in the ways of one who does not return."""
    result = ["$", "Lresult", 0]
    if all(value[0] == "b" for _, value in guards) and (tail[0] in TRUTH or tail[0] in ("call", ".", "$")):
        kinds = {value[1] for _, value in guards}
        if len(kinds) == 1:
            no = kinds == {"false"}
            parts = [negate(test) if no else test for test, _ in guards]
            if tail[0] != "b" or tail[1] != ("true" if no else "false"):
                parts.append(tail)
            whole = ["&&" if no else "||", "", 0, *(part for one in parts for part in (one[3:] if one[0] == ("&&" if no else "||") else [one]))]
            whole = whole if len(whole) > 4 else whole[3]
            yield "value", [whole]
            yield "value", [negate(whole)]
            return
    whole = tail
    for test, value in reversed(guards):
        whole = ["?:", "", 0, test, value, whole]
    yield "value", [whole]
    if len(guards) == 1:
        yield "value", [["?:", "", 0, negate(guards[0][0]), tail, guards[0][1]]]
    chain = assign(result, tail)
    for test, value in reversed(guards):
        inner = chain if chain[3][0] != "if" else chain
        chain = ["{}", "", 0, ["if", "", 0, test, assign(result, value), inner]]
    yield "assigned", [chain[3]]
    if len(guards) == 1:
        test, value = guards[0]
        yield "assigned", [["if", "", 0, negate(test), assign(result, tail), assign(result, value)]]
        if value[0] == "$" and value[1] != "S":
            yield "assigned", [["if", "", 0, negate(test), assign(value, tail)]]
    if tail[0] == "$" and tail[1] != "S":
        yield "assigned", [["if", "", 0, test, assign(tail, value)] for test, value in guards]
        if len(guards) == 2:
            (a, x), (b, y) = guards
            yield "assigned", [["if", "", 0, a, assign(tail, x), ["{}", "", 0, ["if", "", 0, b, assign(tail, y)]]]]
            yield "assigned", [["if", "", 0, b, assign(tail, y)], ["if", "", 0, a, assign(tail, x)]]


def forms(owner: object, body: list, reference: bool = False, constructor: bool = False) -> list[Pattern]:
    """Every form of a helper's body."""
    statements = open_places(body)[3:]
    while len(statements) == 1 and statements[0][0] == "{}":            # a macro's own braces
        statements = statements[0][3:]
    if len(statements) == 1 and statements[0][0] == "do" and statements[0][3][:2] in (["i", "0"], ["nz", ""]):
        statements = statements[0][4][3:]
    if not statements:
        return []
    tail = statements[-1][3] if statements[-1][0] == "return" and len(statements[-1]) == 4 else None
    lead = statements[:-1] if statements[-1][0] == "return" else statements
    found = []
    if lead and lead[-1][0] == "if" and len(lead[-1]) == 6 and tail is None:            # if (c) return a; else return b;
        if (one := returned(lead[-1][4])) and (other := returned(lead[-1][5])):
            lead, tail = [*lead[:-1], lead[-1][:5]], other
    guards = [(one[3], returned(one[4])) for one in lead if one[0] == "if" and len(one) == 5]
    if tail is not None and not lead:
        if tail[0] == "?:":
            found += chosen([(tail[3], tail[4])], tail[5])
        else:
            found.append(("value", [tail]))
            if tail[0] in TRUTH - {"b"}:
                found.append(("value", [negate(tail)]))
    elif tail is not None and len(guards) == len(lead) and all(value for _, value in guards):
        found += chosen(guards, tail)
        if weight(tail) >= 5:
            found.append(("value", [tail]))
    elif not any(map(has_return, lead)):
        found.append(("statements", lead))
        # T x; x = f; return g(x);  is  g(f)
        if tail is not None and len(lead) == 1 and lead[0][0] == "decl" and len(lead[0]) == 4 and weight(tail) >= 1:
            found.append(("value", [filled(tail, {lead[0][1]: lead[0][3]})]))
    else:
        first = lead[0]
        if first[0] == "if" and len(first) == 5 and len(first[4]) == 4 and first[4][3][0] == "return" and len(first[4][3]) == 3:
            rest = lead[1:]
            if rest and not any(map(has_return, rest)):                 # if (c) return; ...  is  if (!c) { ... }
                found.append(("statements", [["if", "", first[2], negate(first[3]), ["{}", "", 0, *rest]]]))
        found.append(("loop", [anything(one) for one in lead]))
    return [Pattern(owner, form, trees, reference, constructor) for form, trees in found]


def filled(node: list, values: dict[str, list]) -> list:
    """The tree with these placeholders replaced; the names are those of locals."""
    if node[0] == "$" and node[1] in values:
        return values[node[1]]
    return [*node[:3], *(filled(child, values) for child in node[3:])]


# comparison -----------------------------------------------------------------------------------------------------------------------

def same(one: list, other: list) -> bool:
    return one[0] == other[0] and one[1] == other[1] and len(one) == len(other) and all(map(same, one[3:], other[3:]))


def named_alike(one: str, other: str) -> bool:
    """The same function or member; what depends on a template has neither a class nor arguments."""
    if one == other:
        return True
    (class_, _, name), (other_class, _, other_name) = one.rpartition("::"), other.rpartition("::")
    return last(name) == last(other_name) and (class_ == other_class or not class_ or not other_class) and \
        ("{" not in name or "{" not in other_name or name == other_name)


def bind(name: str, target: list, bound: dict) -> dict | None:
    if name == "*":
        return bound
    if name in bound:
        return bound if same(bound[name], target) else None
    if name[0] == "L" and target[0] not in ("l", "p", ".", "g", "[]", "*"):
        return None
    return {**bound, name: target}


def unify(pattern: list, target: list, bound: dict) -> dict | None:
    """What the placeholders are when the pattern is the target, or None."""
    kind = pattern[0]
    if kind == "$":
        return bind(pattern[1], target, bound)
    if kind == "&" and len(pattern) == 4 and pattern[3][0] == "$" and target[0] != "&":
        return bind(pattern[3][1], bare(["*", "", target[2], target]), bound)
    if kind == "decl" and target[0] in ("decl", "="):
        variable = ["l", target[1], 0] if target[0] == "decl" else target[3]
        bound, values = bind(pattern[1], variable, bound), (pattern[3:], target[3 if target[0] == "decl" else 4:])
        if bound is None or len(values[0]) != len(values[1]):
            return None
        return unify(values[0][0], values[1][0], bound) if values[0] else bound
    if kind == "=" and target[0] == "decl" and len(target) == 4 and pattern[3][0] == "$":
        bound = bind(pattern[3][1], ["l", target[1], 0], bound)
        return None if bound is None else unify(pattern[4], target[3], bound)
    if kind != target[0] or len(pattern) != len(target):
        return None
    if pattern[1] != target[1] and (kind not in NAMED or not named_alike(pattern[1], target[1])):
        return None
    if kind in BOTH_WAYS and len(pattern) == 5:
        for left, right in ((3, 4), (4, 3)):
            inner = unify(pattern[3], target[left], bound)
            if inner is not None and (inner := unify(pattern[4], target[right], inner)) is not None:
                return inner
        return None
    for one, other in zip(pattern[3:], target[3:]):
        if (bound := unify(one, other, bound)) is None:
            return None
    return bound


# search ---------------------------------------------------------------------------------------------------------------------------

@dataclass
class Place:
    pattern: Pattern
    line: int
    end: int
    bound: dict


def root(node: list) -> tuple:
    kind = "=" if node[0] == "decl" else node[0]
    return kind, len(node) if kind in ("*", "&", "-") else 0, last(node[1]) if kind in NAMED else ""


class Patterns:
    def __init__(self, found: list[Pattern], least: float):
        self.values, self.runs, self.count = defaultdict(list), defaultdict(list), 0
        seen = {}
        for one in found:
            if not one.trees:                               # `return;`: nothing that could be found
                continue
            first = one.trees[0]
            if one.weight < least or first[0] == "$" or not any(map(is_open, one.trees)):
                continue
            if one.form == "statements" and len(one.trees) == 1 and one.weight <= 3 and one.constructor:
                continue
            text = repr([strip_lines(tree) for tree in one.trees])
            if text in seen:
                seen[text].owner.append(one.owner)
                seen[text].reference |= one.reference
                seen[text].calls.add(last(one.owner.name))
                continue
            seen[text] = one
            one.calls = {last(one.owner.name)}
            one.owner = [one.owner]
            self.count += 1
            (self.values if one.form == "value" else self.runs)[root(first)].append(one)

    def places(self, body: list) -> Iterator[Place]:
        yield from self.inside(body, names(body), False)

    def inside(self, node: list, have: set[str], stored: bool) -> Iterator[Place]:
        """`stored`: something is written to it, so that only a function that returns a reference could stand there."""
        for one in self.values.get(root(node), ()):
            if one.names <= have and (not stored or one.reference) and not (node[0] == "call" and last(node[1]) in one.calls):
                yield from self.value(one, node)
        if node[0] == "{}":
            yield from self.block(node[3:], have)
        for at, child in enumerate(node[3:]):
            yield from self.inside(child, have, not at and (node[0] in WRITES or stored and node[0] in (".", "[]")))

    @staticmethod
    def value(one: Pattern, node: list) -> Iterator[Place]:
        tree = one.trees[0]
        if tree[0] in ("&&", "||"):                                     # a part of a longer chain
            size = len(tree) - 3
            for at in range(3, len(node) - size + 1):
                if (bound := unify(tree, [*node[:3], *node[at:at + size]], {})) is not None:
                    yield Place(one, node[at][2], lowest(node[at + size - 1]), bound)
        elif (bound := unify(tree, node, {})) is not None:
            yield Place(one, node[2], lowest(node), bound)

    def block(self, statements: list[list], have: set[str]) -> Iterator[Place]:
        for at, first in enumerate(statements):
            for one in self.runs.get(root(first), ()):
                size = len(one.trees)
                if one.names <= have and at + size <= len(statements):
                    bound = {}
                    for tree, target in zip(one.trees, statements[at:at + size]):
                        if (bound := unify(tree, target, bound)) is None:
                            break
                    else:
                        if one.constructor and not fresh(bound.get("S"), statements[:at]):
                            continue
                        # `m_x = 1;` of its own class is no setter written out.
                        if size > 1 or first[0] != "=" or one.trees[0][3][0] != "." or not own(first[3]) or weight(one.trees[0]) > 4:
                            yield Place(one, first[2], lowest(statements[at + size - 1]), bound)
            if first[0] != "if" or len(first) != 5 or len(first[4]) != 4 or first[4][3][0] not in JUMPS:
                continue
            # if (c) continue; ...  is  if (!c) { ... }
            for one in self.runs.get(("if", 0, ""), ()):
                tree = one.trees[0]
                if len(one.trees) == 1 and len(tree) == 5 and tree[4][0] == "{}" and one.names <= have:
                    bound, rest = unify(tree[3], negate(first[3]), {}), statements[at + 1:]
                    if bound is None or len(tree[4]) - 3 > len(rest) or len(tree[4]) == 3:
                        continue
                    for inner, target in zip(tree[4][3:], rest):
                        if (bound := unify(inner, target, bound)) is None:
                            break
                    else:
                        yield Place(one, first[2], lowest(rest[len(tree[4]) - 4]), bound)
            # if (a) return x; if (b) return x;  is  if (a || b) return x;
            tests, next_ = [first[3]], at + 1
            while next_ < len(statements) and statements[next_][0] == "if" and len(statements[next_]) == 5 and \
                    same(statements[next_][4], first[4]):
                tests.append(statements[next_][3])
                next_ += 1
            if len(tests) > 1 and (at == 0 or statements[at - 1][0] != "if" or not same(statements[at - 1][-1], first[4])):
                whole = ["||", "", first[2], *(part for test in tests for part in (test[3:] if test[0] == "||" else [test]))]
                for one in self.values.get(root(whole), ()):
                    if one.names <= have:
                        yield from self.value(one, whole)


def fresh(object_: list | None, before: list[list]) -> bool:
    """A local that was declared without a value just before: only there could its members have come from a constructor."""
    return object_ is not None and object_[0] == "l" and any(one[:2] == ["decl", object_[1]] and len(one) == 3 for one in before[-3:])


def own(member: list) -> bool:
    return member[0] == "." and member[3][0] == "*" and member[3][3][0] == "this"


def strip_lines(node: list) -> tuple:
    return (node[0], node[1], *map(strip_lines, node[3:]))


def lowest(node: list) -> int:
    return max([node[2], *map(lowest, node[3:])])


# repeated text --------------------------------------------------------------------------------------------------------------------

def runs(body: list, longest: int = 6, least: float = 8.0) -> Iterator[list[list]]:
    """Every run of statements of every block that weighs enough to be a helper."""
    if body[0] == "{}":
        statements = body[3:]
        for start in range(len(statements)):
            for end in range(start + 1, min(start + longest, len(statements)) + 1):
                run = statements[start:end]
                if len(run) == 1 and run[0][0] in ("return", "decl", "break", "continue"):
                    continue
                if sum(map(weight, run)) >= least:
                    yield run
    for child in body[3:]:
        yield from runs(child, longest, least)


def anonymous(run: list[list]) -> str:
    """The run with its locals and parameters numbered in their order."""
    names = {}

    def look(node: list) -> tuple:
        if node[0] in ("l", "p"):
            return "$", names.setdefault(node[1], len(names))
        if node[0] == "decl":
            return "decl", names.setdefault(node[1], len(names)), *map(look, node[3:])
        return node[0], node[1], *map(look, node[3:])

    return repr([look(one) for one in run])
