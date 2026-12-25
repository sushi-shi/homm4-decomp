"""homm4.mac.calls - the calls of a Mac function beside those of ours.

    Mac                            ours
    get_town_building_name         get_town_building_name
    0x3f1150 (156 bytes)           -                                     nobody knows its name
    is_owned_by                    visit > can_enter > is_owned_by       reached through two helpers that CodeWarrior copied
                                   get_x                                 copied there, or gone: that says nothing
"""
from __future__ import annotations

import textwrap

from homm4.mac import leads, ours, tree
from homm4.sema import brief
from homm4.sema.function import selects


def chosen(target: str, reader: leads.Leads) -> list[str]:
    source = ours.source()
    if target in source.order:
        some = [name for name, start in reader.pairing.taken.items() if source.functions[name].unit == target and not tree.LIBRARY.search(name)]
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
        raise SystemExit(f"[mac] {target} has no pair in the Mac program: {', '.join(brief.spelled(names).values())}")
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
            note = ("reached, elsewhere" if called in inside else "-") if called and not tree.LIBRARY.search(called) else "-"
            found.append((label(index), note))
        at = i
        while at < j:
            if here[at].end <= j:
                if not (here[at].name and tree.LIBRARY.search(here[at].name)):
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


def show(target: str) -> int:
    reader = leads.Leads()
    names = chosen(target, reader)
    rows = {name: lines(name, reader) for name in names}
    words = {word for some in rows.values() for row in some for side in row for word in side.split(" > ")} | set(names)
    text = brief.spelled(sorted(word for word in words if word.startswith("?")))
    for name in names:
        start = reader.pairing.taken[name]
        place, beside = reader.address.get(name), reader.beside.get(name)
        alike = reader.version.get(place)
        print(f"\n{text.get(name, name)}")
        print(f"  {hex(place + 0x400000) if place is not None else 'no address'}; Mac {start:#x}, known by `{reader.pairing.how[start]}`; "
              f"2002: {beside.text() if beside else '-'}; US 2.2: "
              f"{'-' if alike is None else 'the same code' if alike == 1 else f'{alike:.2f} of the code'}")
        print(f"  {'Mac':<58}ours")
        for there, here in rows[name]:
            here = " > ".join(text.get(word, word) for word in here.split(" > "))
            there = textwrap.shorten(text.get(there.strip(), there), 56, placeholder="...") if there else ""
            print(f"  {there:<58}{here}"[:230])
    return 0
