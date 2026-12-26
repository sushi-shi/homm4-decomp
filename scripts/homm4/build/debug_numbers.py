"""homm4.build.debug_numbers - which headers stood in front of which: the numbers of the initializers of a unit.

The compiler names the function that fills a variable `_$E` and a number, from one counter for the whole unit. A static member of a
class takes a number too, for a class template once for each instance, and a variable with a constructor takes PROBE. So the number of
a header's constant counts what the headers in front of it declare:

    source, after the preprocessor          counter
    #line 1 "streambuf"                         1       <- a probe, a constant with a constructor of its own, at each change of
      static members of the library            ..          header: its number says what the text in front of it took
    #line 1 "tile_size.h"                      13       <- a probe
      static t_screen_point const k_tile_size...            _$E13 and _$E14 in the map

The debug build had no common header, so the source is compiled without the text of precompiled.h, but for our own va.h.
"""
from __future__ import annotations

import re
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from pathlib import Path

from homm4.compile import cc
from homm4.core import coff, tables, wine
from homm4.core.project import ROOT, sources

NUMBER = re.compile(r"_\$E(\d+)$")
LINE = re.compile(r'#line \d+ "(.*)"')
PROBE = 3
TYPE = "struct t_header_probe { t_header_probe(int); };"


def initializers(data: bytes, unit: str) -> dict[int, tuple[str, tuple[int, ...]]]:
    """Number -> the variable that the initializer fills, empty where it has no name of its own, and the places of its calls."""
    parsed, found = coff.Coff.parse(data, unit), {}
    starts = defaultdict(set)                   # section -> where its functions begin, and the numbers of its initializers
    for one in parsed.symbols:
        if one and one.section > 0 and one.type == coff.FUNCTION_TYPE:
            match = NUMBER.match(one.name)
            starts[one.section].add((one.value, int(match[1]) if match else 0))
    for at, functions in starts.items():
        section, functions = parsed.sections[at - 1], sorted(functions)
        for (start, number), (end, _) in zip(functions, [*functions[1:], (section.size, 0)]):
            if not number:
                continue
            fixups = [one for one in section.relocations if start <= one.offset < end]
            names = [one.symbol.name for one in fixups if one.symbol.section and "$S" not in one.symbol.name
                     and not parsed.sections[one.symbol.section - 1].code]
            found[number] = names[0] if names else "", tuple(one.offset - start for one in fixups if one.kind == coff.REL32)
    return found


def compiled(unit: str, name: str, *extra: str, source: str) -> bytes:
    """What the debug compiler makes of a source: `name`, in the folder of the unit."""
    folder, row = ROOT / "build/debug-numbers" / unit, sources()[unit]
    folder.mkdir(parents=True, exist_ok=True)
    (folder / name).unlink(missing_ok=True)
    wine.gather()
    code, text = wine.run([str(cc.program(row.compiler)), *cc.flags_of(unit, True), *extra, source], cwd=folder,
                          outputs=[folder / name], clock=cc.clock(unit), INCLUDE=cc.search(row.compiler))
    if code:
        raise SystemExit(f"[debug-map] {unit}:\n{text[:2000]}")
    return (folder / name).read_bytes()


def probed(text: str) -> tuple[str, list[str]]:
    """The text with a probe at each change of header, and the header behind each probe."""
    lines, headers = [TYPE], []
    for line in text.splitlines():
        if (match := LINE.match(line)) and (header := match[1].replace("\\\\", "\\").rpartition("\\")[2].lower()) != (headers or [""])[-1]:
            lines.append(f"static t_header_probe const header_probe_{len(headers)}(0);")
            headers.append(header)
        lines.append(line)
    return "\n".join(lines), headers


def show(unit: str) -> list[str]:
    """Where the distance between our numbers and those of 2002 changes, and which of our headers took numbers there. The two lists
    are paired by the places of the calls in the initializers: the counts can differ."""
    path = sources()[unit].path
    text = compiled(unit, f"{path.stem}.i", "/P", "/DPRECOMPILED_H", "/FIva.h", source=wine.drive(path)).decode("latin-1")
    source, headers = probed(text)
    (ROOT / "build/debug-numbers" / unit / "probed.cpp").write_text(source, "latin-1")
    probes, others = {}, {}
    for number, (name, calls) in sorted(initializers(compiled(unit, "probed.obj", "/Foprobed.obj", source="probed.cpp"), unit).items()):
        if match := re.search(r"header_probe_(\d+)", name):
            probes[int(match[1])] = number
        elif not probes or number != max(probes.values()) + 1:                  # a probe has two functions
            others[number] = name, calls
    begin = [probes[at] - PROBE * at for at in range(len(headers))]             # the counter at each change of header
    ours = [(number - PROBE * sum(probe < number for probe in probes.values()), *rest) for number, rest in others.items()]
    theirs = sorted((int(match[1]), one.calls) for one in tables.shapes() if one.unit == unit and (match := NUMBER.match(one.name)))

    def took(last: int, number: int) -> str:
        """Which headers took numbers between two."""
        count = Counter()
        for header, start, end in zip(headers, begin, [*begin[1:], begin[-1]]):
            own = (ROOT / "include/game" / header).is_file() or header == path.name.lower()
            count[header if own else "the library"] += max(0, min(end, number) - max(start, last))
        return ", ".join(f"{header} {number}" for header, number in count.items() if number) or f"the text of {path.name}"

    def title(number: int, name: str) -> str:
        front = [header for header, start in zip(headers, begin) if start <= number]
        where = path.name if number > begin[-1] else front[-1] if front else "the library"
        return f"{name.lstrip('_') or 'an initializer'} in {where}"

    lines, distance, last = [], 0, 0
    for what, i1, i2, j1, j2 in SequenceMatcher(None, [one[2] for one in ours], [one[1] for one in theirs], autojunk=False).get_opcodes():
        if what != "equal":
            names = dict.fromkeys(title(number, name) for number, name, _ in ours[i1:i2] if name)
            if names:
                lines.append(f"    only with us: {', '.join(names)} (from {ours[i1][0]} on)")
            lines += [f"    only in 2002: {', '.join(str(number) for number, _ in theirs[j1:j2])}"] * (j2 > j1)
            if i1 < len(ours) and ours[i1][0] > begin[-1]:
                lines.append(f"    What follows is the text of {path.name} itself, which has other variables than in 2002.")
                break
            continue
        for (number, name, _), (there, _) in zip(ours[i1:i2], theirs[j1:j2]):
            if change := number - there - distance:
                lines += [f"    {title(number, name)}: {number}, in 2002 {there}, {abs(change)} {'more' if change > 0 else 'fewer'} "
                          "than there since the line above.", f"        Ours are from {took(last, number)}"]
                distance = number - there
            last = number
    return [f"{unit}: {len(ours)} initializers, {len(theirs)} in 2002{'' if lines else ', all with the same numbers'}", *lines]
