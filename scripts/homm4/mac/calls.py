"""homm4.mac.calls - the calls of a Mac function beside those of ours.

    Mac                            ours
    get_town_building_name         get_town_building_name
    0x3f1150 (156 bytes)           -                                     nobody knows its name
    is_owned_by                    visit > can_enter > is_owned_by       reached through two helpers that CodeWarrior copied
                                   get_x                                 copied there, or gone: that says nothing
"""
from __future__ import annotations

from homm4.core import tables, tsv
from homm4.mac import leads, ours, tree
from homm4.sema.function import selects


def chosen(target: str, reader: leads.Leads) -> list[str]:
    source = ours.source()
    if target in source.order:
        some = [name for name in reader.pairing.taken
                if name in source.functions and source.functions[name].unit == target and not tree.library(name)]
        return sorted(some, key=lambda name: source.functions[name].place)
    if target.lower().startswith("0x"):
        place = int(target, 16)
        place -= 0x400000 if place >= 0x400000 else 0
        names = [name for name, rva in reader.address.items() if rva == place]
    else:
        names = [name for name in source.functions if selects(target)(name)]
    if not names:
        raise SystemExit(f"[mac] no function {target}")
    if not (paired := [name for name in names if name in reader.pairing.taken]):
        raise SystemExit(f"[mac] {target} has no pair in the Mac program: {', '.join(leads.titles(names).values())}")
    return paired


def lines(name: str, reader: leads.Leads) -> list[tuple[str, str]]:
    """(there, ours), in the order of the calls."""
    pairing, start = reader.pairing, reader.pairing.taken[name]
    here, function = tree.items(name), reader.there.functions[start]
    events = [event for event in function.events if event.kind in ("call", "virtual") or event.kind == "import" and event.what not in tree.NOISE]
    keys, unknown = pairing.keys(start)
    placed = tree.laid(keys, here, {key: pairing.weigh(key) for key in keys if key})
    inside = leads.Reach(name).inside
    found: list[tuple[str, str]] = []

    def label(index: int) -> str:
        if unknown[index] is not None:
            return f"{unknown[index]:#x} ({reader.there.functions[unknown[index]].size} bytes, {len(reader.callers[unknown[index]])} callers)"
        key = keys[index]
        return key[5:] if key.startswith("call ") else f"{key} "

    def path(index: int) -> str:
        above, at = [], 0
        while at <= index:
            if at == index or here[at].end > index:
                above.append(here[at].name or here[at].key)
                at += 1
            else:
                at = here[at].end
        return " > ".join(above)

    def between(a: int, b: int, i: int, j: int) -> None:
        for index in range(a, b):
            called = keys[index][5:] if keys[index] and keys[index].startswith("call ") else None
            note = ("reached, elsewhere" if called in inside else "-") if called and not tree.library(called) else "-"
            found.append((label(index), note))
        at = i
        while at < j:
            if here[at].end <= j:
                if not (here[at].name and tree.library(here[at].name)):
                    found.append(("", path(at)))
                at = here[at].end
            else:
                at += 1

    a = i = 0
    for index, at in placed:
        between(a, index, i, at)
        found.append((label(index), path(at)))
        a, i = index + 1, here[at].end
    between(a, len(events), i, len(here))
    return found


def folded(units: list[str]) -> int:
    """Calls of ours whose name the Mac program contradicts although Complete cannot: LINK kept one copy of equal functions there, so a
    caller that names the wrong one of them has the same bytes. The Mac program has each of them and calls the right one.

    A row is a question, no finding. Instances of one template for types of one size (get and put of bool and char, of int and long) are
    equal in the Mac program, too, so which of them a Mac function is was a choice of the pairing; the debug map of 2002 decides where it
    has one of the two names in the unit. Names of the library are left out: there one function has two."""
    reader, source = leads.Leads(), ours.source()
    places = {row["name"]: int(row["rva"], 16) for row in tsv.read(tables.FOLDS)} | reader.address
    together: dict[int, set[str]] = {}
    for name, place in places.items():
        together.setdefault(place, set()).add(name)
    found = []
    for name, start in sorted(reader.pairing.taken.items(), key=lambda item: item[1]):
        function = source.functions.get(name)
        if function is None or units and function.unit not in units:
            continue
        keys, _ = reader.pairing.keys(start)
        there = {key[5:] for key in keys if key and key.startswith("call ")}
        inside = leads.Reach(name).inside
        for called in sorted(name for name in there - inside if name.startswith("?")):
            place = places.get(called)
            others = sorted(together.get(place, set()) & inside) if place is not None else []
            if others:
                found.append((function.unit, name, called, others, reader.pairing.how.get(reader.pairing.taken.get(called), "the library")))
    text = leads.titles({word for row in found for word in (row[1], row[2], *row[3])})
    for unit, name, called, others, how in found:
        print(f"{unit}: {text.get(name, name)}\n    the Mac calls {text.get(called, called)} (known by `{how}`)\n    ours calls    "
              + "; ".join(text.get(other, other) for other in others))
    print(f"[mac] {len(reader.pairing.taken)} pairs: {len(found)} calls of a function that Complete has in one with the one that the Mac calls")
    return 0


def show(target: str) -> int:
    reader = leads.Leads()
    names = chosen(target, reader)
    rows = {name: lines(name, reader) for name in names}
    words = {word for some in rows.values() for row in some for side in row for word in side.split(" > ")} | set(names)
    text = leads.titles(word for word in words if word.startswith("?"))
    for name in names:
        start = reader.pairing.taken[name]
        place, beside = reader.address.get(name), reader.beside.get(name)
        alike = reader.version.get(place)
        print(f"\n{text.get(name, name)}")
        print(f"  {hex(place + 0x400000) if place is not None else 'no address'}; Mac {start:#x}, known by `{reader.pairing.how[start]}`; "
              f"2002: {beside.verdict if beside else '-'}; US 2.2: "
              f"{'-' if alike is None else 'the same code' if alike == 1 else f'{alike:.2f} of the code'}")
        print(f"  {'Mac':<58}ours")
        for there, here in rows[name]:
            here = " > ".join(text.get(word, word) for word in here.split(" > "))
            there = text.get(there.strip(), there)
            there = there if len(there) < 57 else f"{there[:53]}..."
            print(f"  {there:<58}{here}"[:230])
    return 0
