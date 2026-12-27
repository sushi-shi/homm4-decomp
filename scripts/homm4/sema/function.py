"""homm4.sema.function - one function, found by address or name, with both of its sides.

The retail side is the unit's raw target with the names of symbol_names.tsv, so
it exists for every function. The candidate is our compiled function, when the
unit has source and the object holds it.
"""
from __future__ import annotations

import bisect
import re
import subprocess
import sys
import tempfile
from collections.abc import Callable
from dataclasses import dataclass
from functools import cached_property
from pathlib import Path

from homm4 import model
from homm4.build import build
from homm4.compare import normalize, report
from homm4.compile import claims
from homm4.core import coff, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources


def die(text: str) -> None:
    print(f"[sema] {text}", file=sys.stderr)
    raise SystemExit(2)


@dataclass(frozen=True)
class Statement:
    offset: int
    line: int
    text: str


class SourceMap:
    """The source lines of a compiled function, from the /Zd records of its object."""

    def __init__(self, source: str, statements: list[Statement]):
        self.source, self.statements = source, statements

    def active_at(self, offset: int) -> tuple[Statement, ...]:
        at = bisect.bisect_right([statement.offset for statement in self.statements], offset) - 1
        return tuple(s for s in self.statements if at >= 0 and s.offset == self.statements[at].offset)

    def heads_at(self, offset: int) -> list[Statement]:
        return [statement for statement in self.statements if statement.offset == offset]

    def heading(self, statement: Statement, changed: bool = False) -> str:
        return f"; {'!! ' if changed else ''}{self.source}:{statement.line} | {statement.text}"


def source_map(object_: coff.Coff, name: str) -> SourceMap | None:
    """None for a function without line records in the project's source: the compiler or its library made it."""
    place = next(((symbol, path, line) for symbol, path, line in claims.functions(object_)
                  if symbol.name == name and path is not None), None)
    if place is None:
        return None
    symbol, path, first = place
    text = path.read_text("latin-1").splitlines()
    # The records of a section name a function (line 0) and then count from the line of its opening brace.
    # 32767 stands for code without a line.
    lines, inside = [(0, first)], False
    for at, line in object_.sections[symbol.section - 1].lines:
        if line == 0:
            inside = object_.by_index[at] is symbol
        elif inside and line < 0x7FFF:
            lines.append((at - symbol.value, claims.inside(path, first, line)))
    return SourceMap(str(path.relative_to(ROOT)), [Statement(at, line, text[line - 1].strip())
                                                   for at, line in sorted(lines) if line <= len(text)])


def selects(selector: str) -> Callable[[str], bool]:
    """Whether a decorated name is what the selector means: the same name, or that of `name`, `class::name`
    or of a member of the class template `class`."""
    *scopes, last = selector.split("::")
    if scopes and last == scopes[-1]:
        last = "?0"
    elif scopes and last == f"~{scopes[-1]}":
        last = "?1"
    if scopes:
        own = f"?{last}" + ("" if last in ("?0", "?1") else "@")
        path = own + "".join(f"{scope}@" for scope in reversed(scopes))
        starts = (f"{path}@", f"{path}?%", f"{own}?${scopes[-1]}@")      # ?%: the class stands in an unnamed namespace
    else:
        starts = (f"?{last}@", f"??${last}@", f"@{last}@", f"_{last}@")
    return lambda name: name in (selector, f"_{last}") or name.startswith(starts)


def disassemble(function: coff.Coff) -> str:
    """llvm-objdump's text of an object that holds one function."""
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "function.obj"
        path.write_bytes(function.write())
        done = subprocess.run(["llvm-objdump", "-dr", "--x86-asm-syntax=intel", str(path)],
                              capture_output=True, text=True)
    if done.returncode:
        die(f"llvm-objdump failed:\n{done.stderr.strip()}")
    return done.stdout[done.stdout.index("00000000 <"):]


def single(object_: coff.Coff, name: str) -> coff.Coff | None:
    """The one function `name` of a normalised object."""
    for symbol in object_.symbols:
        if symbol.section > 0 and model.plain(symbol.name) == model.plain(name):
            section = object_.sections[symbol.section - 1]
            used = {id(fixup.symbol): fixup.symbol for fixup in section.relocations}
            return coff.Coff([section], [coff.Symbol(name, 0, 1, symbol.type, symbol.storage), *used.values()])
    return None


class Index:
    """The functions of the executable by address and by name."""

    def __init__(self):
        self.image = Pe(VIEW)
        self.functions = {function.rva: function for function in tables.functions()}
        self.starts = sorted(self.functions)
        self.names = {int(row["rva"], 16): row["name"] for row in tsv.read(model.OUTPUT) if row["kind"] == "function"}

    def title(self, rva: int) -> str:
        return self.names.get(rva) or f"fn_{rva + self.image.base:x}"

    def imported(self, title: str) -> str:
        """The title of a function, or for `fn_<va>` the name that config/symbols/ has for the address, with its tier. In the
        editor most names stand there alone: nothing of ours claims them yet."""
        name = tables.names().get(int(title[3:], 16) - self.image.base) if re.fullmatch(r"fn_[0-9a-f]+", title) else None
        return f"{name.name} [{name.tier}]" if name and name.name != "-" else title

    def owner(self, rva: int) -> int | None:
        """The function that holds an address of .text."""
        at = bisect.bisect_right(self.starts, rva) - 1
        if at >= 0 and rva < self.starts[at] + self.functions[self.starts[at]].size:
            return self.starts[at]
        return None

    def rva(self, selector: str) -> int:
        """0x<va>, 0x<rva>, fn_<va>, a decorated name, or name, class::name when it is one function."""
        if match := re.fullmatch(r"(?:0x|fn_)([0-9a-fA-F]+)", selector):
            value = int(match[1], 16)
            return value - self.image.base if value >= self.image.base else value
        if found := [rva for rva, name in self.names.items() if name == selector]:
            return found[0]
        meant = selects(selector)
        found = [rva for rva, name in self.names.items() if meant(name)]
        if len(found) != 1:
            die(f"{selector}: " + ("no function has this name" if not found else f"{len(found)} functions have this name:\n"
                + "\n".join(f"  {rva + self.image.base:#x}  {self.names[rva]}" for rva in found[:20])))
        return found[0]


class Function:
    def __init__(self, index: Index, selector: str, refresh: bool):
        rva = index.owner(index.rva(selector))
        if rva is None:
            die(f"{selector} is in no function (homm4 sema rva {selector})")
        self.index, self.rva = index, rva
        self.unit, self.size = tables.unit_of(rva), index.functions[rva].size
        self.compiled = self.unit in sources()
        if refresh and self.compiled:
            build.make([self.unit])
            index.names = Index().names
        self.name = index.title(rva)

    @cached_property
    def target(self) -> str:
        if self.compiled:
            object_ = coff.Coff.read(normalize.NORMALIZED / "target" / f"{self.unit}.obj")
        else:
            sizes = {rva: function.size for rva, function in self.index.functions.items()}
            theirs = normalize.retail_functions(coff.Coff.read(normalize.RAW / f"{self.unit}.obj"), sizes,
                                                self.index.image.base)
            _, object_ = normalize.Comparison(coff.Coff(), {self.rva: theirs[self.rva]},
                                              model.Names(self.unit, self.index.image), self.index.image, {}, {}).objects()
        return disassemble(single(object_, self.name))

    @cached_property
    def base(self) -> str:
        if not self.compiled:
            die(f"{self.name} [{self.unit}] has no source: config/units.toml does not have the unit; "
                f"view retail with `homm4 sema disasm {self.rva + self.index.image.base:#x}`")
        function = single(coff.Coff.read(normalize.NORMALIZED / "base" / f"{self.unit}.obj"), self.name)
        if function is None:
            die(f"build/objdiff/base/{self.unit}.obj has no {self.name}: write it above VA("
                f"{self.rva + self.index.image.base:#010x}, {self.size:#x}), or use it so that the compiler emits it")
        return disassemble(function)

    @property
    def score(self) -> float | None:
        return report.functions(self.unit).get(model.plain(self.name)) if self.compiled else None

    @property
    def findings(self) -> list[tuple[str, str]]:
        return [(row["kind"], row["text"]) for row in tsv.read(normalize.FINDINGS / f"{self.unit}.tsv")
                if row["function"] == self.name]

    def source_map(self) -> SourceMap | None:
        """The source lines of our compiled function; None when the compiler made it."""
        names = model.Names(self.unit, self.index.image)
        for row in tsv.read(claims.CLAIMS / f"{self.unit}.tsv"):
            if names.address(row["name"]) == self.rva and row["file"] != "-":
                return source_map(coff.Coff.read(normalize.BASE / f"{self.unit}.obj"), row["name"])
        return None
