"""homm4.match.page - the scores in docs/scores.md, between its two markers.

    config/match_baseline.tsv ----+
    config/link_state.tsv --------+--> docs/scores.md
    config/exact/*.tsv -----------+
    config/retail/*.tsv ----------+
    docs/cleanup/levers.md -------+

It reads committed tables only, so every checkout writes the same block. `homm4 status update` calls it.
"""
from __future__ import annotations

import math
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path

from homm4.cleanliness import levers
from homm4.compile import cc
from homm4.core import tables, tsv
from homm4.core.project import ROOT, sources
from homm4.match import link_state
from homm4.match.ledger import Row

PAGE = ROOT / "docs/scores.md"
START, END = "<!-- match-score:start -->", "<!-- match-score:end -->"
#: What we compile, by the library that the linker map names: `-` are the objects of the program itself.
MODULES = {"-": "game", "haw32m": "smartheap-6.01", "shmfc": "smartheap-6.01", "zlib": "zlib-1.1.3", "htmlhelp": "htmlhelp"}
#: The rest comes as objects.
LIBRARIES = {
    "libcmt": ("C and C++ runtime", "linked from Visual C++'s own `LIBCMT.LIB` and `LIBCPMT.LIB`"),
    "mss32": ("Miles Sound System", "[reconstructed](../vendor/miles-6.1c/README.md), but for the jumps into `Mss32.dll`"),
    "version": ("Windows", "linked from Visual C++'s own `VERSION.LIB`"),
    "directx": ("DirectX 8", "linked from the SDK's own `ddraw.lib`, `dsound.lib` and `dxguid.lib`"),
}


def exact(score: float | None) -> bool:
    return score is not None and score >= 100.0 - 1e-6


def percent(score: float) -> str:
    """Rounded down: 100.00 is only what is exact."""
    return f"{math.floor(score * 100 + 1e-4) / 100:.2f}"


@dataclass(frozen=True)
class Total:
    """Functions and bytes of some units, weighted by size. A function without a row counts as 0."""
    count: int
    bytes: int
    exact: dict[str, int]
    exact_bytes: int            # of the functions that are exact by MAX
    weighted: dict[str, float]

    @classmethod
    def of(cls, rows: dict[int, Row], rvas: list[int], sizes: dict[int, int]) -> Total:
        scored, size = [(rows[rva], sizes[rva]) for rva in rvas if rva in rows], sum(sizes[rva] for rva in rvas)
        return cls(len(rvas), size, {key: sum(exact(getattr(row, key)) for row, _ in scored) for key in ("cur", "max")},
                   sum(part for row, part in scored if exact(row.max)),
                   {key: sum((getattr(row, key) or 0.0) * part for row, part in scored) / (size or 1) for key in ("cur", "max")})


def totals(rows: dict[int, Row]) -> tuple[Total, dict[str, Total], dict[str, Total]]:
    """(the program, each library, each unit with source)"""
    libraries, sizes = {unit.unit: unit.lib for unit in tables.link_order()}, {}
    units, inside = defaultdict(list), defaultdict(list)
    for function in tables.functions():
        unit, sizes[function.rva] = tables.unit_of(function.rva), function.size
        units[unit].append(function.rva)
        inside[libraries[unit]].append(function.rva)
    return (Total.of(rows, [rva for library in MODULES for rva in inside.get(library, ())], sizes),
            {library: Total.of(rows, rvas, sizes) for library, rvas in inside.items()},
            {unit: Total.of(rows, rvas, sizes) for unit, rvas in units.items() if unit in sources()})


def table(align: str, *rows: tuple[str, ...]) -> list[str]:
    """A Markdown table in columns. The first row is the head."""
    widths = [max(len(row[i]) for row in rows) for i in range(len(align))]

    def line(row: tuple[str, ...]) -> str:
        return "| " + " | ".join(cell.rjust(w) if a == "r" else cell.ljust(w) for cell, w, a in zip(row, widths, align)) + " |"

    rule = "| " + " | ".join("-" * (w - 1) + ":" if a == "r" else ":" + "-" * (w - 1) for w, a in zip(widths, align)) + " |"
    return [line(rows[0]), rule, *map(line, rows[1:])]


def linked(state: link_state.State | None) -> tuple[str, list[str]]:
    """(the line above the details, the table inside them) about the linked program."""
    if state is None:
        return "not measured yet", []

    def share(part) -> str:
        return f"{percent(100.0 * part.same / part.bytes)}%" if part.bytes else "-"

    def pair(there: int, here: int) -> str:
        return f"{there:,} / {here:,}" + ("" if there == here else " (differs)")

    whole, differ = state.parts[-1], [f"`{p.name}`" for p in state.parts[:-1] if p.size != p.our_size or p.memory != p.our_memory]
    line = (f"{share(whole)} of the file identical to the original at the same offsets ({whole.same:,} / {whole.bytes:,} bytes; "
            + (f"sizes differ: {', '.join(differ)}" if differ else "all sizes equal") + f"), linked {state.linked}")
    return line, [
        f"**Linked executable and the original** (linked {state.linked}): each section byte for byte at the same file offset, so one",
        "function that is too long or too short moves every byte behind it. The size in memory of `.data` includes `.bss`. The",
        "original is taken as LINK wrote it: [config/retail/post-link-edits.tsv](../config/retail/post-link-edits.tsv) lists what was",
        "changed in the file later. GOG also wrote `.rsrc` anew; there the section of the disc copy counts, whose SHA-256 is known.", "",
        *table("lrrrr", ("Section", "Identical bytes", "Identical", "Size in the file (original / ours)", "Size in memory (original / ours)"),
               *((f"`{p.name}`" if p.name.startswith(".") else p.name, f"{p.same:,} / {p.bytes:,}", share(p), pair(p.size, p.our_size),
                  pair(p.memory, p.our_memory) if p.memory else "") for p in state.parts)), "",
        "The same two programs with each function and variable laid beside the one of its name, wherever it stands. An address in it",
        "is equal if it leads to a thing of the same name on both sides. A function that differs in one byte or one such address",
        "counts as different with all its bytes. Unknown is what refers to something that has no name in the original, mostly in the",
        "libraries. Type information without a name there is equal if all that it holds is, down to the names of the classes. What",
        "nothing refers to counts as different. `homm4 link-diff --beside` lists all of it.", "",
        "Nothing of the program is copied from the original. Seven small C files stand for GameSpy's library,",
        "whose functions LINK dropped: its data, 2,876 bytes of `.bss`, the lengths of 47 functions, and the names of what they",
        "called. What of this is proven, what only GameSpy's own kit shows and what is chosen stands in",
        "[levers.md](cleanup/levers.md#placeholders-of-the-link).", "",
        *table("lrrr", ("Section", "Equal", "Unknown", "Different"),
               *((f"`{p.name}`", *(f"{count:,} ({percent(100.0 * count / size)}%)"
                                         for count in (p.beside, p.unknown, size - p.beside - p.unknown)))
                 for p in state.parts if p.beside for size in [min(p.size, p.memory)])), "",
        *(("Known gaps: data of the original for which we have no variable, listed in",
           "[config/retail/gaps.tsv](../config/retail/gaps.tsv). Nothing is put in their place.", "",
           *table("llrll", ("Address", "Section", "Bytes", "Between", "What it seems to be"),
                  *((f"`{gap.start + 0x400000:#x}`", f"`{gap.section}`", f"{gap.end - gap.start:,}", f"`{gap.before}`, `{gap.after}`",
                     gap.conclusion) for gap in gaps)), "") if (gaps := tables.gaps()) else ())]


def told() -> dict[str, list[str]]:
    """Unit -> its functions that are the original's only because the compiler counts more names in front (`homm4 names-in-front`)."""
    return {row["unit"]: row["turns"].split(" ") for row in tsv.read(cc.IN_FRONT)} if cc.IN_FRONT.is_file() else {}


def in_front() -> list[str]:
    """The line about them."""
    if not (units := told()):
        return []
    count = sum(map(len, units.values()))
    return [f"- Told to the compiler: {count} of them {'is' if count == 1 else 'are'} exact only because a copy of it is told "
            f"[how many names more stood in front](reference/names-in-front.md) of {len(units)} source{'s' * (len(units) > 1)}"]


def exact_link(state: link_state.State | None) -> list[str]:
    """The line about `homm4 link --exact`, with its limits."""
    if state is None:
        return []
    wrong = [(part.bytes - part.same, part.name) for part in state.parts[:-1]]
    left = ", ".join(f"{count:,} in {f'`{name}`' if name.startswith('.') else f'the {name}'}" for count, name in wrong if count)
    table = link_state.EXACT.with_name
    choices, checksums, moved, marks = (len(list(tsv.read(table(f"{name}.tsv")))) if table(f"{name}.tsv").is_file() else 0
                                        for name in ("fold", "checksum", "order", "mark"))
    return [f"- Exact link: the same objects with [what only chance decided told to a copy of LINK](reference/exact-link.md). Recovered "
            f"structure goes into the source and shortens its tables ({choices:,} choices among equal functions, {checksums} checksums, "
            f"{moved:,} blocks of sections moved inside their objects, {marks} marks of the type information): "
            f"{'wrong bytes: ' + left if left else 'no byte is wrong'}, linked {state.linked}"]


def block(rows: dict[int, Row], state: link_state.State | None) -> str:
    whole, libraries, _ = totals(rows)
    units = defaultdict(int)
    for unit in tables.link_order():
        units[unit.lib] += 1
    line, sections = linked(state)
    flagged = sum(row.exact for row in levers.rows())
    return "\n".join([
        START, "",
        f"**Windows `heroes4.exe`: {percent(whole.weighted['max'])}% matched (MAX)**", "",
        f"- Functions exact: {whole.exact['max']:,} / {whole.count:,} ({percent(100.0 * whole.exact['max'] / whole.count)}%), "
        f"{percent(100.0 * whole.exact_bytes / whole.bytes)}% of the code by size",
        *([f"- Not solved: {flagged} of them {'is' if flagged == 1 else 'are'} exact only through a "
           "[flagged lever](cleanup/levers.md), source of ours that steers the compiler"] if flagged else []), *in_front(),
        f"- Linked executable: {line}", *exact_link(link_state.read(link_state.EXACT)), "",
        "<details><summary>Details</summary>", "",
        f"Weighted by size over {whole.bytes:,} bytes of code. A function that is not exact counts with the part of it that is equal.", "",
        *table("lrrl", ("Score", "Functions exact", "Weighted", "Meaning"),
               ("CUR", f"{whole.exact['cur']:,}", f"{percent(whole.weighted['cur'])}%", "last measured score"),
               ("MAX", f"{whole.exact['max']:,}", f"{percent(whole.weighted['max'])}%", "best result for each function's current source")), "",
        *sections,
        *table("lrrr", ("Module", "Units", "Functions exact MAX", "Fuzzy MAX"),
               *((f"`{name}`", f"{units[library]:,}",
                  f"{total.exact['max']:,} / {total.count:,} ({percent(100.0 * total.exact['max'] / total.count)}%)",
                  f"{percent(total.weighted['max'])}%") for library, name in MODULES.items() if library in libraries
                 for total in [libraries[library]])), "",
        "Libraries (outside the scores):", "",
        *table("lrrl", ("Library", "Functions", "Code (B)", "Where it comes from"),
               *((name, f"{libraries[library].count:,}", f"{libraries[library].bytes:,}", origin)
                 for library, (name, origin) in LIBRARIES.items())), "",
        "The scores of each function are in [config/match_baseline.tsv](../config/match_baseline.tsv).", "",
        "</details>", "", END])


def replace(path: Path, start: str, end: str, content: str) -> bool:
    text = path.read_text()
    if text.count(start) != 1 or text.count(end) != 1 or text.index(start) >= text.index(end):
        raise SystemExit(f"[status] {path.name} needs one {start} followed by one {end}")
    fresh = text[:text.index(start)] + content + text[text.index(end) + len(end):]
    return tsv.write_if_changed(path, fresh.encode())


def write(rows: dict[int, Row]) -> bool:
    return replace(PAGE, START, END, block(rows, link_state.read()))


def write_image(key: str, whole: Total) -> bool:
    """Only the selected editor's block. Its ledger has no game link or library statistics."""
    start, end = (f"<!-- {key}-match-score:{side} -->" for side in ("start", "end"))
    content = "\n".join([start, "",
        f"[Last checkpoint](../config/match_baseline.{key}.tsv) for {whole.bytes:,} bytes of code.", "",
        *table("lrr", ("Score", "Functions exact", "Weighted by size"),
               *((title, f"{whole.exact[field]:,} / {whole.count:,}", f"{percent(whole.weighted[field])}%")
                 for title, field in (("Per-function best (MAX)", "max"), ("Last build (CUR)", "cur")))), "",
        *(part for line in in_front() for part in (line, "")), end])
    return replace(PAGE, start, end, content)
