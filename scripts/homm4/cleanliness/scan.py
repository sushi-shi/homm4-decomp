"""homm4.cleanliness.scan - what clang sees in the game's sources, for `homm4 debt`.

    src/game/*.cpp  include/game/*.h  --libclang-->  build/debt/UNIT.json   sites: kind, detail, file, line, text
                                                                            declarations: what `debt` compares between files

A header is read with the first unit that includes it. A unit is read again when one of its files or this one changes.
"""
from __future__ import annotations

import hashlib
import json
import re
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path

from clang import cindex
from clang.cindex import CursorKind as K
from clang.cindex import TypeKind as T

from homm4.compile import cc
from homm4.core import clang, cpp_tokens
from homm4.core.project import ROOT, sources

CACHE = ROOT / "build/debt"
JOBS = 6
FOLDERS = (ROOT / "src/game", ROOT / "include/game")
#: A name that says only where the thing lies, or that nobody knows it.
PLACEHOLDER = re.compile(r"(?:^|_)(?:unknown|unk|field|sub|fn)(?:_?\d*|_[0-9a-f]+)?$|unknown", re.I)
THROUGH = (K.UNEXPOSED_EXPR, K.PAREN_EXPR)
NUMBERS = {T.INT, T.UINT, T.SHORT, T.USHORT, T.LONG, T.ULONG, T.CHAR_S, T.SCHAR, T.UCHAR, T.FLOAT, T.DOUBLE, T.LONGLONG}
COMPARE = {"EQ", "NE", "LT", "GT", "LE", "GE"}


@cache
def texts() -> dict[Path, str]:
    return {path: path.read_text("latin-1") for folder in FOLDERS for path in folder.iterdir() if path.suffix in (".cpp", ".h")}


@cache
def included(path: Path) -> tuple[Path, ...]:
    return tuple(header for name in cc.INCLUDE.findall(texts()[path]) if (header := FOLDERS[1] / name) in texts())


@cache
def closure(path: Path) -> list[Path]:
    """The game's headers that a file reaches, in the order in which they are met."""
    found, open_ = {}, [path]
    while open_:
        for header in included(open_.pop()):
            if header not in found:
                found[header] = None
                open_.append(header)
    return list(found)


def units() -> dict[str, Path]:
    return {unit: row.path for unit, row in sources().items() if row.path in texts()}


@cache
def owners() -> dict[str, list[Path]]:
    """Unit -> its source and the headers that are read with it."""
    seen, found = set(), {}
    for unit, path in units().items():
        found[unit] = [path, *(header for header in closure(path) if header not in seen)]
        seen.update(found[unit])
    return found


def strip(cursor):
    """The expression inside of parentheses and conversions."""
    while cursor.kind in THROUGH and len(children := list(cursor.get_children())) == 1:
        cursor = children[0]
    return cursor


def bare(type_) -> str:
    return re.sub(r"\b(const|volatile) ?| (const|volatile)\b", "", type_.get_canonical().spelling).strip()


def is_enum(type_) -> bool:
    return type_.get_canonical().kind == T.ENUM


def pointee(type_):
    type_ = type_.get_canonical()
    return type_.get_pointee() if type_.kind in (T.POINTER, T.LVALUEREFERENCE) else None


def bases(record) -> set[str]:
    found, open_ = set(), [record]
    while open_:
        for child in (open_.pop().get_definition() or record).get_children():
            if child.kind == K.CXX_BASE_SPECIFIER and (name := bare(child.type)) not in found:
                found.add(name)
                open_.append(child.type.get_canonical().get_declaration())
    return found


def cast(cursor) -> str:
    """What a static_cast changes."""
    inner = [child for child in cursor.get_children() if child.kind.is_expression()]
    if not inner:
        return "other"
    source, target = strip(inner[-1]), cursor.type
    from_, to = bare(source.type), bare(target)
    if is_enum(target):
        if source.kind == K.INTEGER_LITERAL:
            return "a number as enum"
        return "same type" if from_ == to else "enum to enum" if is_enum(source.type) else "int to enum"
    if from_ == to:
        return "same type"
    if to == "void":
        return "void"
    if (a := pointee(source.type) or source.type) and (b := pointee(target)):
        if bare(a) == bare(b):
            return "same type"
        return "to a base" if bare(b) in bases(a.get_canonical().get_declaration()) else "to a derived class"
    if is_enum(source.type):
        return "enum to int"
    if target.get_canonical().kind == T.BOOL:
        return "to bool"
    return "float" if {from_, to} & {"float", "double"} else "between integers"


class Scan:
    def __init__(self, unit: str):
        self.files = {str(path): path for path in owners()[unit]}
        self.sites, self.records = {}, []
        self.lines = {name: texts()[path].split("\n") for name, path in self.files.items()}
        self.unit = cindex.Index.create().parse(str(units()[unit]), clang.arguments())
        for cursor in self.unit.cursor.get_children():
            if cursor.location.file and cursor.location.file.name in self.files:
                self.walk(cursor, [])

    def text(self, cursor) -> str:
        """The source between the ends of a cursor."""
        start, end = cursor.extent.start, cursor.extent.end
        if start.file is None or start.file.name not in self.files or end.file is None or end.file.name != start.file.name:
            return ""
        return texts()[self.files[start.file.name]].encode("latin-1")[start.offset:end.offset].decode("latin-1")

    def site(self, kind: str, detail: str, cursor, note: str = "") -> None:
        place = cursor.location if cursor.location.file else cursor.extent.start
        name = place.file.name if place.file else ""
        if name in self.files:
            line = self.lines[name][place.line - 1].strip()
            self.sites[kind, name, place.offset] = (kind, detail, str(self.files[name].relative_to(ROOT)), place.line, note or line)

    def record(self, kind: str, name: str, value: str, cursor) -> None:
        file = cursor.location.file.name
        if file in self.files:
            self.records.append((kind, name, value, str(self.files[file].relative_to(ROOT)), cursor.location.line))

    def walk(self, cursor, above: list) -> None:
        look = getattr(self, cursor.kind.name.lower(), None)
        if look:
            look(cursor, above)
        if PLACEHOLDER.search(cursor.spelling) and cursor.kind.is_declaration() and cursor.kind != K.NAMESPACE:
            self.site("placeholder", cursor.kind.name.lower().removesuffix("_decl"), cursor, cursor.spelling)
        above.append(cursor)
        for child in cursor.get_children():
            self.walk(child, above)
        above.pop()

    # casts ----------------------------------------------------------------------------------------------------------

    def cxx_static_cast_expr(self, cursor, above):
        self.site("static_cast", cast(cursor), cursor)

    def cxx_reinterpret_cast_expr(self, cursor, above):
        target = bare(cursor.type)
        self.site("reinterpret_cast", "to char*" if target in ("char *", "unsigned char *") else "other", cursor)

    def cxx_const_cast_expr(self, cursor, above):
        self.site("const_cast", "", cursor)

    def cstyle_cast_expr(self, cursor, above):
        if cursor.extent.start.file and self.text(cursor).startswith("("):
            self.site("C cast", bare(cursor.type), cursor)

    def cxx_functional_cast_expr(self, cursor, above):
        if is_enum(cursor.type) or cursor.type.get_canonical().kind in NUMBERS:
            self.site("C cast", f"{bare(cursor.type)}(x)", cursor)

    # bool, enums and numbers ----------------------------------------------------------------------------------------

    def unexposed_expr(self, cursor, above):
        if above and above[-1].kind in THROUGH:
            return
        inner, kind = strip(cursor), cursor.type.get_canonical().kind
        if kind == T.BOOL and inner.kind == K.INTEGER_LITERAL:
            self.site("0 or 1 as bool", "", cursor)
        elif kind in NUMBERS and inner.kind == K.CXX_BOOL_LITERAL_EXPR:
            equal = above and above[-1].kind == K.BINARY_OPERATOR and above[-1].binary_operator.name in COMPARE
            if above and above[-1].kind == K.BINARY_OPERATOR and not equal:
                target = next(iter(above[-1].get_children())).referenced
                if target and target.kind == K.FIELD_DECL and target.is_bitfield() and target.get_bitfield_width() == 1:
                    return
            self.site("true or false as number", "compared" if equal else "stored", cursor)
        elif kind in NUMBERS and is_enum(inner.type) and above and not self.is_count(inner):
            parent = above[-1]
            if parent.kind == K.VAR_DECL and bare(parent.type) in ("int", "unsigned int", "short", "char", "unsigned char"):
                self.site("enum kept as int", "local or variable", cursor)
            elif parent.kind == K.RETURN_STMT:
                self.site("enum kept as int", "result", cursor)
            elif parent.kind == K.BINARY_OPERATOR and parent.binary_operator.name == "Assign":
                target = next(iter(parent.get_children())).referenced
                if not (target and target.kind == K.FIELD_DECL and target.is_bitfield()):
                    self.site("enum kept as int", "assignment", cursor)

    @staticmethod
    def is_count(cursor) -> bool:
        """An enumerator that serves as a number: a size, or one of an enum without a name."""
        named = cursor.referenced if cursor.kind == K.DECL_REF_EXPR else None
        return bool(named and named.kind == K.ENUM_CONSTANT_DECL
                    and (re.search(r"count|size|max|min", named.spelling) or named.semantic_parent.is_anonymous()))

    def binary_operator(self, cursor, above):
        name, sides = cursor.binary_operator.name, [strip(child) for child in cursor.get_children()]
        if name in COMPARE and len(sides) == 2:
            for one, other in (sides, sides[::-1]):
                literal = strip(next(iter(one.get_children()), one)) if one.kind == K.UNARY_OPERATOR else one
                # `type < 0` asks whether there is a type at all; the game's asserts say it the same way.
                sign = name in ("LT", "GE") and self.text(one) == "0"
                if literal.kind == K.INTEGER_LITERAL and is_enum(other.type) and not sign:
                    self.site("number for an enum", "comparison", one, f"{self.text(cursor)}   [{bare(other.type)}]")
        elif name == "Assign":
            for at in range(len(above) - 1, -1, -1):
                parent, child = above[at], above[at + 1] if at + 1 < len(above) else cursor
                if parent.kind in (K.IF_STMT, K.WHILE_STMT, K.DO_STMT, K.FOR_STMT, K.SWITCH_STMT):
                    parts = list(parent.get_children())
                    where = {K.IF_STMT: parts[:1], K.WHILE_STMT: parts[:1], K.SWITCH_STMT: parts[:1], K.DO_STMT: parts[-1:],
                             K.FOR_STMT: []}[parent.kind]
                    if child in where:
                        self.site("assignment in a condition", "", cursor)
                    break
                if not parent.kind.is_expression():
                    break
        elif name == "Comma" and not any(parent.kind == K.FOR_STMT for parent in above[-3:]):
            self.site("comma operator", "", cursor)

    def case_stmt(self, cursor, above):
        value = next(iter(cursor.get_children()), None)
        switch = next((parent for parent in reversed(above) if parent.kind == K.SWITCH_STMT), None)
        if switch and value and strip(value).kind == K.INTEGER_LITERAL:
            subject = strip(next(iter(switch.get_children())))
            if is_enum(subject.type):
                self.site("number for an enum", "case", cursor)

    def integer_literal(self, cursor, above):
        text = self.text(cursor)
        if not text or not text[0].isdigit() or int(re.sub(r"[uUlL]+$|i64$", "", text), 0) < 3:
            return
        outer = [parent.kind for parent in above]
        if K.ENUM_CONSTANT_DECL in outer or K.INIT_LIST_EXPR in outer or K.CASE_STMT in outer[-1:]:
            return
        if outer[-2:] == [K.FOR_STMT, K.BINARY_OPERATOR]:
            self.site("bare number", "loop bound", cursor)
            return
        for parent in reversed(above):
            if parent.kind == K.VAR_DECL:
                if parent.type.kind == T.CONSTANTARRAY:
                    self.site("bare number", "array size", cursor)
                elif not parent.type.is_const_qualified():
                    self.site("bare number", "in code", cursor)
                return
            if parent.kind == K.FIELD_DECL:
                self.site("bare number", "bit field" if parent.is_bitfield() else "array size", cursor)
                return
        self.site("bare number", "in code", cursor)

    # control flow ---------------------------------------------------------------------------------------------------

    def goto_stmt(self, cursor, above):
        self.site("goto", "", cursor)

    def compound_stmt(self, cursor, above):
        if above and above[-1].kind == K.COMPOUND_STMT:
            self.site("bare block", "", cursor)

    def conditional_operator(self, cursor, above):
        if above and above[-1].kind == K.COMPOUND_STMT:
            self.site("condition as statement", "", cursor)

    # what the compiler writes ----------------------------------------------------------------------------------------

    def if_stmt(self, cursor, above):
        parts = list(cursor.get_children())
        if len(parts) != 2:
            return
        body = parts[1]
        inside = list(body.get_children()) if body.kind == K.COMPOUND_STMT else [body]
        if inside and inside[0].kind == K.CXX_DELETE_EXPR and len(inside) <= 2:
            what = re.sub(r"^delete\s*(\[\])?\s*", "", self.text(inside[0]))
            if what and re.fullmatch(rf"{re.escape(what)}\s*(!=\s*0)?", self.text(parts[0])):
                self.site("compiler expansion", "check before delete", cursor)

    def member_ref_expr(self, cursor, above):
        if cursor.spelling.startswith("~"):
            self.site("compiler expansion", "destructor call", cursor)

    def call_expr(self, cursor, above):
        if cursor.spelling in ("operator new", "operator delete"):
            self.site("compiler expansion", cursor.spelling, cursor)

    def constructor(self, cursor, above):
        self.function(cursor, above)
        if not cursor.is_definition() or not cursor.is_copy_constructor():
            return
        fields = self.fields(cursor.semantic_parent)
        body = next((child for child in cursor.get_children() if child.kind == K.COMPOUND_STMT), None)
        copied = {match[0] for match in re.findall(r"\b(\w+)\s*\(\s*\w+\s*\.\s*(\w+)\s*\)", self.text(cursor)) if match[0] == match[1]}
        if body and not list(body.get_children()) and set(fields) <= copied:
            self.site("compiler expansion", "copy constructor", cursor)

    def cxx_method(self, cursor, above):
        self.function(cursor, above)
        if cursor.spelling == "operator=" and cursor.is_definition():
            fields = self.fields(cursor.semantic_parent)
            pairs = re.findall(r"\b(\w+)\s*=\s*\w+\s*\.\s*(\w+)\s*;", self.text(cursor))
            count = self.text(cursor).count(";")
            if fields and set(fields) <= {a for a, b in pairs if a == b} and count == len(pairs) + 1:
                self.site("compiler expansion", "assignment operator", cursor)

    @staticmethod
    def fields(record) -> list[str]:
        return [child.spelling for child in record.get_children() if child.kind == K.FIELD_DECL]

    # declarations, compared between files by `debt` -------------------------------------------------------------------

    @staticmethod
    def scope(cursor) -> str:
        names, parent = [cursor.spelling], cursor.semantic_parent
        while parent and parent.kind != K.TRANSLATION_UNIT:
            names.append(parent.spelling if parent.kind != K.NAMESPACE or not parent.is_anonymous() else "-")
            parent = parent.semantic_parent
        return "::".join(reversed(names))

    def tokens(self, text: str) -> str:
        return " ".join(cpp_tokens.code_tokens(text))

    def class_decl(self, cursor, above):
        if cursor.is_definition() and cursor.spelling and not cursor.is_anonymous():
            name = self.scope(cursor).removesuffix(cursor.spelling) + cursor.displayname
            self.record("class", name, self.tokens(self.text(cursor)), cursor)

    struct_decl = class_template = class_decl

    def enum_decl(self, cursor, above):
        values = [(child.spelling, child.enum_value) for child in cursor.get_children() if child.kind == K.ENUM_CONSTANT_DECL]
        if values:
            self.record("enum", self.scope(cursor) if not cursor.is_anonymous() else "-", json.dumps(values), cursor)

    def function(self, cursor, above):
        body = next((child for child in cursor.get_children() if child.kind == K.COMPOUND_STMT), None)
        in_source = cursor.location.file.name.endswith(".cpp")
        if body is not None:
            self.record("function", self.scope(cursor), self.tokens(self.text(body)), cursor)
        elif cursor.kind == K.FUNCTION_DECL and in_source and cursor.linkage == cindex.LinkageKind.EXTERNAL:
            self.record("declared in a source", self.scope(cursor), self.tokens(self.text(cursor)), cursor)

    function_decl = destructor = function_template = function

    def var_decl(self, cursor, above):
        inside = any(parent.kind == K.COMPOUND_STMT for parent in above)
        start = next((child for child in cursor.get_children() if child.kind.is_expression()), None)
        in_source = cursor.location.file.name.endswith(".cpp")
        if cursor.storage_class == cindex.StorageClass.EXTERN and in_source and start is None:
            self.record("declared in a source", self.scope(cursor), self.tokens(self.text(cursor)), cursor)
        elif start is not None and start.kind == K.INIT_LIST_EXPR and cursor.type.get_canonical().kind == T.CONSTANTARRAY:
            if len(list(start.get_children())) >= 4:
                self.record("table", self.scope(cursor), self.tokens(self.text(start)), cursor)
        elif not inside and cursor.type.is_const_qualified() and cursor.semantic_parent.kind in (K.TRANSLATION_UNIT, K.NAMESPACE):
            text = self.tokens(self.text(cursor))
            self.record("constant", self.scope(cursor), text[text.find(cursor.spelling) + len(cursor.spelling):].strip(), cursor)


def key(unit: str) -> str:
    """Everything that the facts of a unit come from."""
    parts = [Path(__file__).read_bytes(), Path(clang.__file__).read_bytes(), "\n".join(map(str, owners()[unit])).encode()]
    parts += [texts()[path].encode("latin-1") for path in (units()[unit], *closure(units()[unit]))]
    return hashlib.sha256(b"\0".join(parts)).hexdigest()


def read(unit: str) -> dict:
    path, now = CACHE / f"{unit}.json", key(unit)
    if path.is_file() and (old := json.loads(path.read_text()))["key"] == now:
        return old
    scan = Scan(unit)
    errors = [f"{Path(d.location.file.name).name if d.location.file else '-'}:{d.location.line}: {d.spelling}"
              for d in scan.unit.diagnostics if d.severity >= cindex.Diagnostic.Error]
    found = {"key": now, "sites": list(scan.sites.values()), "records": scan.records, "errors": errors}
    CACHE.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(found))
    return found


def every(names: list[str]) -> dict[str, dict]:
    clang.mirror()
    with ProcessPoolExecutor(JOBS) as pool:
        return dict(zip(names, pool.map(read, names, chunksize=4)))


def gather(names: list[str]) -> tuple[dict[str, list], dict[str, list], list[str]]:
    """(sites by kind, declarations by kind, errors of clang) of these units."""
    sites, records, errors = defaultdict(list), defaultdict(list), []
    for found in every(names).values():
        for site in found["sites"]:
            sites[site[0]].append(tuple(site[1:]))
        for row in found["records"]:
            records[row[0]].append(tuple(row[1:]))
        errors += found["errors"]
    return sites, records, errors
