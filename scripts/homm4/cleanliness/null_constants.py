"""homm4 null-constants - where a pointer takes the literal 0, including in an assert.

    homm4 null-constants [UNIT...]                  game sources and their headers
    homm4 --image editor null-constants [UNIT...]   the editor's own files
    homm4 null-constants --fix [UNIT...]            change only the proven pointer zeros

As in homm3, ask for the file location of a token passed to a macro. Its expansion location
would give the start of the macro instead. Never rewrite a zero that the macro itself supplies.

A zero in an assert stays if the debug map has this text: `m_cache != 0` is how the original spelled it. The last line counts these.
"""
from __future__ import annotations

import argparse
import ctypes
import re
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path

from clang import cindex
from clang.cindex import CursorKind as K
from clang.cindex import TypeKind as T

from homm4.compile import cc
from homm4.core import clang, image, tsv
from homm4.core.project import ROOT, sources

POINTERS = {T.POINTER, T.MEMBERPOINTER, T.BLOCKPOINTER}
CASTS = {K.CSTYLE_CAST_EXPR, K.CXX_STATIC_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR, K.CXX_FUNCTIONAL_CAST_EXPR}
DECLS = {K.VAR_DECL, K.PARM_DECL, K.FIELD_DECL}
FUNCTIONS = {K.FUNCTION_DECL, K.CXX_METHOD, K.FUNCTION_TEMPLATE, K.CONVERSION_FUNCTION}
TOKEN = re.compile(rb"(?<!\w)(0|NULL)(?!\w)")


def written(location: cindex.SourceLocation) -> tuple[str, int]:
    """The offset in a source file, in bytes even when tabs or CRLFs precede it."""
    file, offset = cindex.c_object_p(), ctypes.c_uint()
    cindex.conf.lib.clang_getFileLocation(location, ctypes.byref(file), None, None, ctypes.byref(offset))
    return (cindex.File(file).name if file else "", offset.value)


def operand_type(value) -> str:
    """A dependent index can hide a known element type, as in the script factory table."""
    kind = value.type.get_canonical().kind
    if kind == T.DEPENDENT and value.kind == K.ARRAY_SUBSCRIPT_EXPR:
        base = next(value.get_children()).type.get_canonical()
        if base.kind == T.POINTER:
            return base.get_pointee().get_canonical().kind.name
        if base.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY, T.DEPENDENTSIZEDARRAY):
            return base.get_array_element_type().get_canonical().kind.name
    return kind.name


def target(literal, parents) -> str:
    """The first conversion of the literal. Stop at an integer cast even inside a pointer cast."""
    operand = literal
    for parent in reversed(parents):
        kind = parent.kind
        if kind == K.PAREN_EXPR or (kind == K.UNEXPOSED_EXPR and parent.type.kind in (T.INVALID, literal.type.kind)):
            operand = parent
            continue
        # B<0>* p = 0 has two literals. The first is part of the type.
        if kind in DECLS and literal.location.offset < parent.location.offset:
            return "INT"
        if kind in CASTS and list(parent.get_children())[-1] != operand:
            return "INT"
        if kind in CASTS or kind in DECLS or kind == K.UNEXPOSED_EXPR:
            return parent.type.get_canonical().kind.name
        # Aggregates and templates can lack an implicit conversion node.
        if kind == K.INIT_LIST_EXPR:
            aggregate = parent.type.get_canonical()
            if aggregate.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY):
                return aggregate.element_type.get_canonical().kind.name
            for field, value in zip(aggregate.get_fields(), parent.get_children()):
                if value == operand:
                    return field.type.get_canonical().kind.name
        if kind == K.RETURN_STMT:
            for owner in reversed(parents):
                if owner.kind in FUNCTIONS:
                    return owner.result_type.get_canonical().kind.name
        if kind == K.BINARY_OPERATOR and parent.binary_operator.name.upper() in ("EQ", "NE", "ASSIGN"):
            for other in parent.get_children():
                if other != operand:
                    return operand_type(other)
        if kind == K.CALL_EXPR and parent.type.kind == T.DEPENDENT:
            # When other operator overloads are visible clang keeps the unresolved infix call.
            args = list(parent.get_children())
            if len(args) == 3 and args[1].type.kind == T.OVERLOAD and args[1].referenced:
                if args[1].referenced.spelling in ("operator==", "operator!="):
                    return operand_type(args[2] if args[0] == operand else args[0])
        if kind == K.CONSTRUCTOR:
            member = None
            for child in parent.get_children():
                if child == operand:
                    if member is not None:
                        return member.type.get_canonical().kind.name
                    break
                member = child if child.kind == K.MEMBER_REF else None
        break
    return "INT"


def sites(unit, files: dict[str, bytes]):
    """Only tokens in the selected project's files. One macro argument can have several uses."""
    conversions = defaultdict(set)
    parents = []

    def walk(cursor):
        if cursor.kind == K.INTEGER_LITERAL:
            name, offset = written(cursor.location)
            if name in files and TOKEN.match(files[name], offset):
                conversions[name, offset].add(target(cursor, parents))
            return
        parents.append(cursor)
        for child in cursor.get_children():
            walk(child)
        parents.pop()

    for cursor in unit.cursor.get_children():
        file = cursor.location.file
        if file and file.name in files:
            walk(cursor)
    return conversions


def read(source: Path):
    texts = cc.project_texts(source)
    unit = clang.parse(source, texts, assertions=True)
    own = image.pin().get("sources", "game")
    files = {str(path): text.encode("latin-1") for path, text in texts.items() if path.parent.name == own}
    errors = [str(d) for d in unit.diagnostics if d.severity >= cindex.Diagnostic.Error]
    return sites(unit, files), errors


@cache
def proven() -> re.Pattern:
    """The asserts whose text the debug map has. It cuts a text after 32 characters and writes `...`; blanks may differ. Of a cut one the
    beginning decides for all of it, as in `dynamic_cast<t_actual const*>(this) != 0`; `homm4 debug-map --text` proves the rest."""
    found = []
    for row in tsv.read(ROOT / "config/symbols/variables.tsv"):
        if row["kind"] == "assert":
            words = re.findall(r"\w+|\S", row["name"].removesuffix("..."))
            found.append(r"\s*".join(map(re.escape, words)) + (r"[^;]*" if row["name"].endswith("...") else r"\s*\)"))
    return re.compile(rf"\bassert\(\s*(?:{'|'.join(found)})".encode())


def findings(data: bytes, conversions: dict[int, set[str]]):
    pointers = {kind.name for kind in POINTERS}
    original = [match.span() for match in proven().finditer(data)]
    for offset, types in sorted(conversions.items()):
        token = TOKEN.match(data, offset)
        if not token:
            raise ValueError(f"source changed at offset {offset}")
        if types <= pointers:
            if token[0] == b"0":
                yield offset, "proven" if any(start < offset < end for start, end in original) else "zero-pointer"
        elif types & pointers:
            yield offset, "mixed"
        elif token[0] == b"NULL":
            yield offset, "check-NULL"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 null-constants", description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("unit", nargs="*")
    parser.add_argument("--fix", action="store_true")
    parser.add_argument("--errors", action="store_true", help="show the diagnostics of the files clang could only read in part")
    parser.add_argument("-j", "--jobs", type=int, default=4)
    args = parser.parse_args(argv)
    own = image.pin().get("sources", "game")
    units = {name: row.path for name, row in sources().items() if row.path.parent == ROOT / "src" / own}
    if unknown := set(args.unit) - set(units):
        parser.error(f"not a source of {image.KEY}: {', '.join(sorted(unknown))}")
    files = sorted({units[name] for name in (args.unit or units)})
    clang.mirror()
    by_file = defaultdict(lambda: defaultdict(set))
    incomplete = 0
    with ProcessPoolExecutor(args.jobs) as pool:
        for path, (conversions, errors) in zip(files, pool.map(read, files)):
            if errors:
                incomplete += 1
                if args.errors:
                    for error in errors:
                        print(f"{path.stem}: {error}")
            for (name, offset), types in conversions.items():
                by_file[Path(name)][offset].update(types)
    counts = Counter()
    for path in sorted(by_file):
        data = path.read_bytes()
        edits = []
        for offset, reason in findings(data, by_file[path]):
            counts[reason] += 1
            if reason == "proven":
                continue
            line = data.count(b"\n", 0, offset) + 1
            column = offset - data.rfind(b"\n", 0, offset)
            print(f"{path.relative_to(ROOT)}:{line}:{column} {reason}")
            if args.fix and reason == "zero-pointer":
                edits.append(offset)
        if edits:
            for offset in reversed(edits):
                data = data[:offset] + b"NULL" + data[offset + 1:]
            path.write_bytes(data)
    print(f"[null-constants] {counts['zero-pointer']} pointer zeros{' changed' if args.fix else ''}, "
          f"{counts['proven']} proven by an assert of the debug build, {counts['mixed']} mixed uses, {counts['check-NULL']} other NULL, "
          f"{incomplete} of {len(files)} units read in part")
    return 0
