"""homm4.compile.claims - which compiled function is which definition, and which address it claims.

    VA(0x00401450, 0x20b)                       the claim: address and size
    static std::string insert_commas(int n)
    {                                           <- line 57 of the .bf record that /Zd puts
        ...                                        into the object beside the function's name

The compiler itself says which name a definition got: every function in the
object has its source file and the line of its opening brace. So nothing here
parses C++; it finds the brace on that line, the claim lines above the
definition, and hashes the definition's tokens for the ledger.

    build/objdiff/base/<unit>.obj + its sources  -->  build/gen/claims/<unit>.tsv

    kind  function  a definition in our sources (`rva` is `-` when it claims none)
          init      a static initializer, `_$E12`: the n-th of the object is the n-th that the
                    executable's initializer table lists for the unit
          data      DATA_AT(0x...) above a variable
"""
from __future__ import annotations

import argparse
import re
from bisect import bisect_right
from collections import defaultdict
from functools import cache
from pathlib import Path
from typing import Callable, NamedTuple

from homm4.census.link_order import initializers
from homm4.compile import placements
from homm4.compile.cc import BASE, headers
from homm4.core import coff, cpp_tokens, image, line_numbers, tables, tsv, wine
from homm4.core.exact_link import plain
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources

CLAIMS = ROOT / image.path("build/gen/claims")
HEADER = ["rva", "size", "name", "kind", "file", "line", "hash"]
#: Macros of include/game/va.h that stand above a definition.
MACROS = {"VA", "DATA_AT"}


class Definition(NamedTuple):
    claims: tuple[tuple[str, ...], ...]     # (macro, argument, ...)
    line: int
    hash: str


class Tokens:
    """The tokens of one source file without comments and spaces."""

    def __init__(self, path: Path):
        self.path, self.text = path, path.read_text("latin-1")
        self.items = [t for t in cpp_tokens.tokens(self.text) if t.kind not in ("comment", "space")]
        self.starts = [0, *(match.end() for match in re.finditer("\n", self.text))]
        self.lines = [bisect_right(self.starts, token.start) for token in self.items]

    def claims(self, at: int) -> tuple[tuple[tuple[str, ...], ...], int]:
        """The claim macros that start at token `at`, and the token behind them."""
        found = []
        while self.items[at].text in MACROS and self.items[at + 1].text == "(":
            end = next(i for i in range(at, len(self.items)) if self.items[i].text == ")")
            found.append(tuple(self.items[i].text for i in range(at, end) if self.items[i].text not in "(,"))
            at = end + 1
        return tuple(found), at

    def directive(self, at: int) -> bool:
        """Whether token `at` stands on a preprocessor line."""
        return self.text[self.starts[self.lines[at] - 1]:].lstrip().startswith("#")

    def definition(self, line: int) -> Definition | None:
        """The function whose body opens on `line`."""
        low, high = bisect_right(self.lines, line - 1), bisect_right(self.lines, line)
        braces = [i for i in range(low, high) if self.items[i].text == "{"]
        brace = next((i for i in braces if self.items[i - 1].text in (")", "const", "try")), None)
        if brace is None:
            # zlib's parameters are declared behind the parenthesis: `f(a) int a; {`.
            if low not in braces:
                return None
            brace = low
        start = brace
        while start and not self.directive(start - 1) and self.items[start - 1].text not in (";", "{", "}"):
            if self.items[start - 1].text == ":" and self.items[start - 2].text in ("public", "protected", "private"):
                break
            start -= 1
        # Macros that end without a semicolon can stand in front, MFC's END_MESSAGE_MAP(): the claims begin the definition.
        start = next((at for at in range(start, brace) if self.items[at].text in MACROS and self.items[at + 1].text == "("), start)
        end = self.closing(brace)
        claims, start = self.claims(start)
        text = self.text[self.items[start].start:self.items[end].end]
        return Definition(claims, self.lines[start], cpp_tokens.fingerprint(text))

    def closing(self, brace: int) -> int:
        depth = 0
        for at in range(brace, len(self.items)):
            depth += {"{": 1, "}": -1}.get(self.items[at].text, 0)
            if not depth:
                return at
        # Both branches of an #if open a brace: take the first `}` that starts a line.
        return next(at for at in range(brace, len(self.items))
                    if self.items[at].text == "}" and self.items[at].start in self.starts)

    def of(self, macro: str) -> list[int]:
        """The tokens that open a claim of this kind; its #define is none."""
        return [at for at, token in enumerate(self.items) if token.text == macro and not self.directive(at)]


@cache
def tokens(path: Path) -> Tokens:
    return Tokens(path)


@cache
def places() -> dict[str, Path]:
    """The project's files by the name that the compiler gives them."""
    own = [folder for folder in wine.GAME_FOLDERS if folder.is_relative_to(ROOT / "src")]      # another image has two
    return {wine.drive(path).lower(): path for folder in (*own, ROOT / "include", ROOT / "vendor")
            for path in folder.rglob("*") if path.is_file()}


def functions(object_: coff.Coff) -> list[tuple[coff.Symbol, Path | None, int]]:
    """(symbol, project file or None, line of the opening brace) of each function. No file: it stands in none of the project, or its file has
    no function there, because the object was made from another version of it."""
    file, waiting, found = None, None, []
    for symbol in object_.symbols:
        if symbol.storage == coff.FILE:
            name = symbol.aux.rstrip(b"\0").decode("latin-1")
            file = places().get(name.lower())
        elif symbol.type == coff.FUNCTION_TYPE and symbol.section > 0:
            waiting = symbol
        elif symbol.name == ".bf" and waiting is not None:
            number = int.from_bytes(symbol.aux[4:6], "little")
            line = opening(file, number, waiting.name) if file else None
            found.append((waiting, file if line else None, line or number))
            waiting = None
    return found


def opening(path: Path, number: int, symbol: str) -> int | None:
    """The line of the opening brace to which the compiler gives this number, if a function begins there. Behind a `#line` that goes back,
    two functions can have the same number: then the one that SYMBOL names."""
    lines = line_numbers.lines(path, number)
    if len(lines) == 1:
        return lines[0]
    text = tokens(path)
    begins = {line: found for line in lines if (found := text.definition(line))}
    if len(begins) > 1:
        name = symbol.lstrip("?").partition("@")[0]
        at = {line: bisect_right(text.lines, line) for line in begins}
        head = {line: [token.text for token, place in zip(text.items[max(0, at[line] - 400):at[line]], text.lines[max(0, at[line] - 400):at[line]])
                       if place >= begins[line].line] for line in begins}
        begins = {line: found for line, found in begins.items() if name in head[line]} or begins
    return next(iter(begins), None)


def brace(path: Path, line: int) -> int:
    """The line of the opening brace, from the line that `functions` gives: that of a constructor in its class without initializers is
    the one above the brace, `t_a()`."""
    text = tokens(path)
    at = bisect_right(text.lines, line)
    above = at and at < len(text.items) and text.items[at].text == "{" and text.items[at - 1].text == ")" and text.definition(line) is None
    return text.lines[at] if above else line


def inside(path: Path, first: int, count: int) -> int:
    """The line whose number is `count` more than that of the opening brace on line `first`. If `#line` goes back in a function, two
    lines have one number: the brace or the empty line above it, and the statement for which it stands there. So the last one."""
    if line_numbers.numbers(path) is None:
        return first + count
    text = tokens(path)
    brace = next(at for at in range(bisect_right(text.lines, first - 1), len(text.items)) if text.items[at].text == "{")
    lines = line_numbers.lines(path, line_numbers.number(path, first) + count)
    return max((line for line in lines if first <= line <= text.lines[text.closing(brace)]), default=first)


def common(equal: list[list[bool]]) -> list[list[int]]:
    """How many pairs in order the first i lines and the first j columns allow, for every i and j."""
    rows = [[0] * (len(equal[0]) + 1)]
    for line in equal:
        above, row = rows[-1], [0]
        for at, match in enumerate(line):
            row.append(above[at] + 1 if match else max(above[at + 1], row[at]))
        rows.append(row)
    return rows


def certain(ours: list, retail: list, same: Callable[[object, object], bool]) -> list[tuple[object, object]]:
    """The pairs that stand in every longest pairing in order: those on a longest one that share their place with no other."""
    if not ours or not retail:
        return []
    equal = [[same(left, right) for right in retail] for left in ours]
    before, behind = common(equal), common([line[::-1] for line in equal[::-1]])
    places = defaultdict(list)
    for i, line in enumerate(equal):
        for j, match in enumerate(line):
            if match and before[i][j] + 1 + behind[len(ours) - 1 - i][len(retail) - 1 - j] == before[-1][-1]:
                places[before[i][j]].append((ours[i], retail[j]))
    return [pairs[0] for _, pairs in sorted(places.items()) if len(pairs) == 1]


def initializer_pairs(unit: str, object_: coff.Coff, image: Pe) -> tuple[list[tuple[coff.Symbol, int]], int, int]:
    """(ours, RVA) of the static initializers in their order, how many we have and how many the executable has. If that is not the
    same, a header or a variable is missing or too many: then those are paired whose bytes leave no choice."""
    ours = [fixup.symbol for section in object_.sections if section.name == ".CRT$XCU"
            for fixup in sorted(section.relocations, key=lambda fixup: fixup.offset)]
    retail = [rva for rva in initializers(image) if tables.unit_of(rva) == unit]
    if len(ours) == len(retail):
        return list(zip(ours, retail)), len(ours), len(retail)
    sizes = {function.rva: function.size for function in tables.functions()}

    def equal(symbol: coff.Symbol, rva: int) -> bool:
        section = object_.sections[symbol.section - 1]
        code, theirs = bytearray(section.data[symbol.value:]), bytearray(image.read(rva, sizes[rva]))
        if len(code) < len(theirs) or any(code[len(theirs):].strip(b"\x90\xcc")):
            return False
        for fixup in section.relocations:
            at = fixup.offset - symbol.value
            if 0 <= at < len(theirs):
                code[at:at + 4] = theirs[at:at + 4]
        return code[:len(theirs)] == theirs

    return certain(ours, retail, equal), len(ours), len(retail)


def initializer_rows(unit: str, object_: coff.Coff) -> list[list[object]]:
    pairs, ours, retail = initializer_pairs(unit, object_, Pe(VIEW))
    if ours != retail:
        print(f"[claims] {unit}: {ours} static initializers, the executable has {retail}: {len(pairs)} paired by their bytes")
    sizes = {function.rva: function.size for function in tables.functions()}
    return [[f"{rva:#x}", f"{sizes[rva]:#x}", symbol.name, "init", "-", "-", "-"] for symbol, rva in pairs]


def data_rows(object_: coff.Coff, files: set[Path], reached: set[Path]) -> list[list[object]]:
    """DATA_AT(address) above a variable: the object's symbol with that identifier. A static of a C file is called _shi_regions$S22143.
    A static of a function is called _?s_instance@?1??get@...: the name, then the function's.
    In a constructor it is _?s_instance@?1???0t_table@...: ?0 and the class, in a destructor ?1.
    `files` have functions in the object. Of a header that is only `reached` every inline function may be expanded, and its
    static is in the object all the same: there the function that the symbol names has to stand above the claim."""
    names, private = defaultdict(set), set()
    for symbol in object_.symbols:
        if symbol.storage in (coff.EXTERNAL, coff.STATIC) and symbol.type != coff.FUNCTION_TYPE:
            match = re.match(r"_?\?(\w+)@|_(\w+)(?:\$S\d+)?$", symbol.name)
            if match:
                names[match[1] or match[2]].add(symbol.name)
                if symbol.storage == coff.STATIC:
                    private.add(symbol.name)
    rows = []
    for path in sorted(files | reached):
        text = tokens(path)
        for at in text.of("DATA_AT"):
            (_, address), = text.claims(at)[0]
            words = []
            for token in text.items[text.claims(at)[1]:]:
                if token.text in (";", "=", "(", "["):
                    break
                words.append(token)
            found = names.get(words[-1].text, set())
            if len(found) > 1 or path not in files: # statics of functions: the function is the last one named above
                owners = defaultdict(set)
                for symbol in found:
                    if match := re.search(r"\?\?(?:\?[01])?(\w+)@", symbol):
                        owners[match[1]].add(symbol)
                named = [i for i, token in enumerate(text.items[:at]) if token.text in owners]
                found = owners[text.items[named[-1]].text] if named else found if path in files else set()
                if named and len(found) > 1: # get_keyword(t_numeric_type) and get_keyword(t_boolean_type): the parameters
                    behind = [token.text for token in text.items[named[-1]:at]]
                    types = [name for name in behind[:behind.index(")")] if name.startswith("t_")] if ")" in behind else []
                    found = {symbol for symbol in found if all(f"{name}@" in symbol for name in types)} or found
            if len(found) > 1:              # t_traits<t_table>::prefix and t_traits<t_font>::prefix: the names in front of ::
                classes = [token.text for token in words[:-1] if token.text.startswith("t_")]
                found = {symbol for symbol in found if all(f"{name}@" in symbol for name in classes)} or found
            where = f"{path.relative_to(ROOT)}:{text.lines[at]}"
            if len(found) > 1:
                raise SystemExit(f"[claims] {where}: {words[-1].text} is several symbols: {', '.join(sorted(found))}")
            if found:                       # an extern of a header may be unused in this unit
                kind = "static" if found <= private else "data"
                rows.append([f"{int(address, 16) - 0x400000:#x}", "-", *found, kind, path.relative_to(ROOT),
                             text.lines[at], "-"])
    return rows


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 claims", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    named = parser.add_mutually_exclusive_group(required=True)
    named.add_argument("unit", nargs="?")
    named.add_argument("--unit", dest="option", metavar="UNIT", help="the same")
    args = parser.parse_args(argv)
    unit = args.unit or args.option
    object_ = coff.Coff.read(BASE / f"{unit}.obj")
    rows, files, used = [], {sources()[unit].path}, set()
    placed = placements.read()
    for symbol, path, line in functions(object_):
        if path is None:
            continue                        # a header of the compiler
        files.add(path)
        found = tokens(path).definition(line)
        if found is None:
            rows.append(["-", "-", symbol.name, "function", path.relative_to(ROOT), line, "-"])
            continue
        rva = size = "-"
        if not image.own(path):             # a file of the game: the table says where the image has the function
            at, room, kind = placed.get((unit if symbol.storage == coff.STATIC else "-", plain(symbol.name)), (0, 0, ""))
            if kind == "function":
                rva, size = f"{at:#x}", f"{room:#x}"
        for macro, *arguments in found.claims if image.own(path) else ():
            if macro == "VA":
                rva, size = f"{int(arguments[0], 16) - 0x400000:#x}", f"{int(arguments[1], 16):#x}"
                if (path, line) in used:
                    raise SystemExit(f"[claims] {path.relative_to(ROOT)}:{line}: VA stands above a template "
                                     f"with several instances, {symbol.name} among them")
                used.add((path, line))
        rows.append([rva, size, symbol.name, "function", path.relative_to(ROOT), found.line, found.hash])
    own = sources()[unit].path
    claimed = sum(1 for path, _ in used if path == own)
    if image.own(own) and claimed != len(tokens(own).of("VA")):
        raise SystemExit(f"[claims] {own.relative_to(ROOT)} has {len(tokens(own).of('VA'))} VA lines, but only "
                         f"{claimed} stand directly above a function that the object holds")
    rows += initializer_rows(unit, object_) + data_rows(object_, set(filter(image.own, files)), set(filter(image.own, headers(own))))
    tsv.write(CLAIMS / f"{unit}.tsv", HEADER, rows)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
