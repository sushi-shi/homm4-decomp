"""homm4.vc6.trace - what the inline pass did, and a replay of its rules.

The trace of tools/vc6/shim.c has a line for each event, its fields parted by tabs:

    root       flags of the body, FUNCTION                                 a function is about to be compiled
    call       line, whether in a copy, inline_depth and _recursion, FUNCTION or nothing     each call of a body, in order;
                                                                           line 1 has the opening brace, 0 is no line
    listed                                                                 the last call is a site of the body
    site       depth, sites left, budget, size so far, whether the arguments fit, depth allowed, FUNCTION
    argument                                                               the last call is none: an argument is in the way
    statement                                                              the site stays a call: an argument is in the way
    copy       flags of the body, whether it returns an object             the site gets a copy, whose calls follow
    expanded   depth                                                       the copy stays
    FUNCTION   name, and when this unit defines it: cost, two words of flags

A body first lists its sites and then decides them in order. The rules:

    budget(function)   = twice its cost, at least inlineBudgetFloor and at most inlineBudgetCap
    a site is refused    when its cost is above both inlineFreeCost and the budget that is left
    a copy             costs its cost (nothing up to inlineFreeCost) and what its own sites spent
    budget(copy)       = what is left / the sites left, this one included
"""
from __future__ import annotations

import re
from dataclasses import dataclass, field

from homm4.core.project import sources
from homm4.vc6 import places, shim

STATES = 0x18000            # a body that has exception states
KEPT, FORCED = 0x40, 0x2000
NEVER = (("flags", 0x200, "has a try block"), ("more", 0x1000, "has a __try block"), ("more", 0x400, "is naked"))
DEEPEST = 8                 # copies inside of copies, unless a pragma says less
IN_PLACE = "an argument is an object that is built in place"
NO_DIGITS = str.maketrans("", "", "0123456789")


@dataclass(frozen=True)
class Function:
    name: str
    cost: int | None = None         # None: another unit defines it
    flags: int = 0
    more: int = 0


@dataclass
class Call:
    line: int
    copied: bool
    pragmas: int
    callee: Function | None         # None: through a pointer
    argument: bool = False
    site: Site | None = None

    @property
    def expanded(self) -> bool:
        return bool(self.site and self.site.expanded)


@dataclass
class Site:
    depth: int
    left: int
    budget: int
    size: int
    fits: bool
    allowed: int
    statement: bool = False
    copy: tuple[int, bool] | None = None
    expanded: bool = False
    calls: list[Call] = field(default_factory=list)     # those of the copy


@dataclass
class Root:
    state: int
    function: Function
    calls: list[Call] = field(default_factory=list)


def _function(fields: list[str]) -> Function:
    return Function(fields[0], int(fields[1]), int(fields[2], 16), int(fields[3], 16)) if fields[1:] else Function(fields[0])


class Trace:
    def __init__(self, text: str):
        self.rows = [line.split("\t") for line in text.splitlines()]
        self.at = 0

    def take(self, *events: str) -> list[str] | None:
        """The fields of the next event, if it is one of these."""
        if self.rows[self.at][0] not in events:
            return None
        self.at += 1
        return self.rows[self.at - 1][1:]

    def roots(self) -> list[Root]:
        found = []
        while row := self.take("root"):
            root = Root(int(row[0], 16), _function(row[1:]))
            root.calls = self.body(1)
            found.append(root)
        if self.rows[self.at:] != [["end"]]:
            raise SystemExit(f"[vc6] the trace has an unexpected event: {self.rows[self.at]}")
        return found

    def body(self, depth: int) -> list[Call]:
        calls, sites = [], []
        while (row := self.take("call")) is not None:
            calls.append(Call(int(row[0]), row[1] != "0", int(row[2], 16), _function(row[3:]) if row[3:] else None))
            calls[-1].argument = self.take("argument") is not None
            if self.take("listed") is not None:
                sites.append(calls[-1])
        for call in sites:
            call.site = self.site(depth, call.callee)
        return calls

    def site(self, depth: int, callee: Function) -> Site:
        row = self.take("site")
        if row is None or int(row[0]) != depth or _function(row[6:]).name != callee.name:
            raise SystemExit(f"[vc6] the trace has {self.rows[self.at - 1]} where {callee.name} is due")
        site = Site(depth, *map(int, row[1:4]), row[4] == "1", int(row[5]))
        site.statement = self.take("statement") is not None
        if row := self.take("copy"):
            site.copy = int(row[0], 16), row[1] == "1"
            site.calls = self.body(depth + 1)
            if self.rows[self.at] == ["expanded", str(depth)]:
                self.at += 1
                site.expanded = True
        return site


def of(unit: str) -> list[Root]:
    return Trace((shim.capture(unit) / "trace.txt").read_text("latin-1")).roots()


# ---------------------------------------------------------------- the rules
@dataclass(frozen=True)
class Rules:
    """The numbers of one build."""
    floor: int
    cap: int
    free: int
    largest: int
    save_limit: int


def rules(unit: str) -> Rules:
    row = sources()[unit]
    values = [places.place(row.compiler, "C2.DLL", name).value
              for name in ("inlineBudgetFloor", "inlineBudgetCap", "inlineFreeCost", "inlineSizeCap")]
    first = "C1.DLL" if row.path.suffix.lower() == ".c" else "C1XX.DLL"
    return Rules(*values, places.place(row.compiler, first, "inlineSaveLimit").value)


def not_a_site(root: Root, call: Call, known: Rules) -> str | None:
    """Why a call is not even considered."""
    callee = call.callee
    if callee is None:
        return "through a pointer"
    if callee.cost is None:
        return "defined in another unit"
    for word, bit, reason in NEVER:
        if getattr(callee, word) & bit:
            return reason
    if not callee.flags & KEPT:
        return (f"not inline, cost {callee.cost} of {known.save_limit} or more" if callee.cost >= known.save_limit
                else "the first pass keeps no copy of it")
    if callee.flags & 0x100 and not root.state & STATES:
        return "has exception states, the caller has none"
    if callee.flags & 0x100 and call.copied:
        return "has exception states, called from a copy"
    if callee.flags & 0x10 and not call.pragmas & 0xF00:
        return "recursive"
    return IN_PLACE if call.argument else None


Bodies = dict[str, tuple[int, bool, list[Call]]]


def bodies(roots: list[Root]) -> Bodies:
    """What a copy of each function has: flags, whether it returns an object, and its calls. A function that was never
    copied was compiled itself; then its name tells whether it returns an object."""
    found: Bodies = {}

    def look(calls: list[Call]) -> None:
        for call in calls:
            if call.site and call.site.copy:
                found.setdefault(call.callee.name, (*call.site.copy, call.site.calls))
                look(call.site.calls)

    for root in roots:
        look(root.calls)
    for root in roots:
        found.setdefault(root.function.name,
                         (root.state, bool(re.search(r"[AEGI]\?A[VUT]", root.function.name)), root.calls))
    return found


@dataclass
class Decision:
    call: Call
    depth: int
    budget: int                 # before the site; 0 when it is none
    reason: str | None          # None: the call is replaced by a copy
    left: int = 0               # sites that share the budget, this one included
    size: int = 0               # of the function so far
    copied: bool = False        # also when the copy is thrown away


class Replay:
    """The decisions about a function, worked out from its calls, their costs and flags. Only that an argument is in the
    way is taken from the trace. With `bodies` it also works out what the compiler would do if the function itself had
    some `tuples` more or fewer, or some `sites` behind its last one, or if the bodies of some callees were longer or
    shorter (`longer`, by name)."""

    def __init__(self, root: Root, known: Rules, bodies: Bodies | None = None, tuples: int = 0, sites: int = 0,
                 longer: dict[str, int] | None = None):
        self.root, self.known, self.bodies, self.size = root, known, bodies or {}, root.function.cost + tuples
        self.longer = longer or {}
        self.decisions: list[Decision] = []
        self.complete = True                            # false: a copy is needed whose calls nobody has seen
        self.body(root.calls, min(max(2 * self.size, known.floor), known.cap), 1, sites)

    def body(self, calls: list[Call], budget: int, depth: int, more: int = 0) -> int:
        """Decide the sites of a body; returns what they spent."""
        whole, reasons = budget, [not_a_site(self.root, call, self.known) for call in calls]
        left = reasons.count(None) + more
        for call, reason in zip(calls, reasons):
            if reason:
                self.decisions.append(Decision(call, depth, 0, reason))
                continue
            cost, forced = call.callee.cost + self.longer.get(call.callee.name, 0), bool(call.callee.flags & FORCED)
            decision = Decision(call, depth, budget, self.refusal(call.site, depth, cost, budget, forced), left, self.size)
            self.decisions.append(decision)
            if not decision.reason:
                decision.copied = True
                flags, object_, inside = self.copy(call)
                if not forced:
                    budget -= cost if cost > self.known.free else 0
                    self.size += cost
                if flags & STATES and object_:          # its cost is spent all the same
                    decision.reason = "returns an object and has exception states"
                else:
                    spent = self.body(inside, int(budget / max(left, 1)), depth + 1)
                    if not forced:
                        budget -= spent
                        self.size += spent
            left -= 1
        return whole - budget

    @property
    def path(self) -> list[str | None]:
        """Which rule decided each call, without the numbers."""
        return [one.reason and one.reason.translate(NO_DIGITS) for one in self.decisions]

    def copy(self, call: Call) -> tuple[int, bool, list[Call]]:
        if call.site and call.site.copy:
            return *call.site.copy, call.site.calls
        self.complete &= call.callee.name in self.bodies
        return self.bodies.get(call.callee.name, (0, False, []))

    def refusal(self, site: Site | None, depth: int, cost: int, budget: int, forced: bool) -> str | None:
        allowed = site.allowed if site else DEEPEST
        if depth > allowed:
            return f"deeper than {allowed}"
        if not forced and cost > self.known.free and cost > budget:
            return f"cost {cost}, budget {budget}"
        if not forced and self.size > self.known.largest:
            return f"the function has grown to {self.size}"
        if site and not site.fits:
            return "the arguments do not fit the parameters"
        return IN_PLACE if site and site.statement else None

    @property
    def wrong(self) -> list[str]:
        """Where the trace has another decision or another number."""
        found = []
        for one in self.decisions:
            site, is_site = one.call.site, one.left > 0
            if is_site != (site is not None):
                found.append(f"{one.call}: {'should be a site' if is_site else one.reason}")
            elif site:
                if (site.depth, site.left, site.budget, site.size) != (one.depth, one.left, one.budget, one.size):
                    found.append(f"{one.call}: should be {one.depth, one.left, one.budget, one.size}")
                if (site.copy is not None, site.expanded) != (one.copied, one.reason is None):
                    found.append(f"{one.call}: {one.reason or 'should get a copy and keep it'}")
        return found
