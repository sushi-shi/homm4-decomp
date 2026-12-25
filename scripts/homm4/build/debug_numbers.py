"""homm4.build.debug_numbers - which headers stood in front of which: the numbers of the initializers of a unit.

The compiler names the function that fills a variable `_$E` and a number, from one counter for the whole unit. A static member of a
class takes a number too, for a class template once for each instance, and a variable with a constructor takes PROBE. So the number of
a header's constant counts what the headers in front of it declare:

    source, after the preprocessor          counter
    #line 1 "streambuf"                         1       <- a probe, a constant with a constructor of its own, at each change of
      static members of the library            ..          header: its number says what the text in front of it took
    #line 1 "tile_size.h"                      13       <- a probe
      static t_screen_point const k_tile_size...            _$E13 and _$E14 in the map

The debug build had no common header, so the source is compiled without the text of precompiled.h.
"""
from __future__ import annotations

import re
from collections import Counter
from pathlib import Path

from homm4.compile import cc
from homm4.core import coff, tables, wine
from homm4.core.project import ROOT, sources

NUMBER = re.compile(r"_\$E(\d+)$")
LINE = re.compile(r'#line \d+ "(.*)"')
PROBE = 3
TYPE = "struct t_header_probe { t_header_probe(int); };"


def initializers(data: bytes, unit: str) -> dict[int, str]:
    """Number -> the variable that the initializer fills; empty where it has no name of its own."""
    found = {}
    for function in (parsed := coff.Coff.parse(data, unit)).symbols:
        if function and function.section > 0 and (match := NUMBER.match(function.name)):
            section = parsed.sections[function.section - 1]
            after = min((one.value for one in parsed.symbols if one and one.section == function.section and NUMBER.match(one.name)
                         and one.value > function.value), default=section.size)
            names = [one.symbol.name for one in section.relocations if function.value <= one.offset < after
                     and one.symbol.section and not parsed.sections[one.symbol.section - 1].code and "$S" not in one.symbol.name]
            found[int(match[1])] = names[0] if names else ""
    return found


def compiled(unit: str, name: str, *extra: str, source: str) -> bytes:
    """What the debug compiler makes of a source: `name`, in the folder of the unit."""
    folder, row = ROOT / "build/debug-numbers" / unit, sources()[unit]
    folder.mkdir(parents=True, exist_ok=True)
    (folder / name).unlink(missing_ok=True)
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
    """Where the distance between our numbers and those of 2002 changes, and which of our headers took numbers there."""
    path = sources()[unit].path
    text = compiled(unit, f"{path.stem}.i", "/P", "/DPRECOMPILED_H", source=wine.drive(path)).decode("latin-1")
    source, headers = probed(text)
    (ROOT / "build/debug-numbers" / unit / "probed.cpp").write_text(source, "latin-1")
    probes, others = {}, {}
    for number, name in sorted(initializers(compiled(unit, "probed.obj", "/Foprobed.obj", source="probed.cpp"), unit).items()):
        if match := re.search(r"header_probe_(\d+)", name):
            probes[int(match[1])] = number
        elif not probes or number != max(probes.values()) + 1:                  # a probe has two functions
            others[number] = name
    begin = [probes[at] - PROBE * at for at in range(len(headers))]             # the counter at each change of header
    ours = [(number - PROBE * sum(probe < number for probe in probes.values()), name) for number, name in others.items()]
    theirs = sorted(int(match[1]) for one in tables.shapes() if one.unit == unit and (match := NUMBER.match(one.name)))
    lines, distance, last = [], 0, 0
    for (number, name), there in zip(ours, theirs):
        if number - there != distance:
            took = Counter()
            for header, start, end in zip(headers, begin, [*begin[1:], begin[-1]]):
                own = (ROOT / "include/game" / header).is_file() or header == path.name.lower()
                took[header if own else "the library"] += max(0, min(end, number) - max(start, last))
            where = [header for header, start in zip(headers, begin) if start <= number][-1] if number <= begin[-1] else "the end of the unit"
            change = number - there - distance
            lines += [f"    {name.lstrip('_') or 'an initializer'} in {where}: {number}, in 2002 {there}, {abs(change)} "
                      f"{'more' if change > 0 else 'fewer'} than there in front of it. Ours are from",
                      "        " + (", ".join(f"{header} {count}" for header, count in took.items() if count) or "templates at the end of the unit")]
            distance = number - there
            if len(ours) != len(theirs):
                lines.append("    What follows cannot be paired: the one has other initializers than the other.")
                break
        last = number
    same = not lines and len(ours) == len(theirs)
    return [f"{unit}: {len(ours)} initializers, {len(theirs)} in 2002{', all with the same numbers' if same else ''}", *lines]
