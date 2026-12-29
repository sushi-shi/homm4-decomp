"""homm4.cleanliness.scan - what clang sees in the selected image's sources, for `homm4 debt`.

    src/ and include/ of this image  --libclang-->   build/shared/debt/     sites: kind, detail, file, line, text
                                                                            declarations: what `debt` compares between files

A header is read with the first unit that includes it. A unit is read again when one of its files or this one changes.
"""
from __future__ import annotations

import json
import re
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache, lru_cache
from itertools import takewhile
from pathlib import Path

from clang import cindex
from clang.cindex import CursorKind as K
from clang.cindex import TypeKind as T

from homm4.compile import cc
from homm4.core import clang, cpp_tokens, image, shared
from homm4.core.project import ROOT, sources

JOBS = 6
SOURCE = image.GAME if image.IS_GAME else image.pin()["sources"]
FOLDERS = (ROOT / "src" / SOURCE, ROOT / "include" / SOURCE)
#: A name that says only where the thing lies, or that nobody knows it.
PLACEHOLDER = re.compile(r"(?:^|_)(?:unknown|unk|field|sub|fn)(?:_?\d*|_[0-9a-f]+)?$|unknown", re.I)
THROUGH = (K.UNEXPOSED_EXPR, K.PAREN_EXPR)
INTEGERS = {T.INT, T.UINT, T.SHORT, T.USHORT, T.LONG, T.ULONG, T.CHAR_S, T.SCHAR, T.UCHAR, T.LONGLONG}
NUMBERS = INTEGERS | {T.FLOAT, T.DOUBLE}
COMPARE = {"EQ", "NE", "LT", "GT", "LE", "GE"}
#: Classes and names that measure something on the screen or on the map.
GEOMETRY = re.compile(r"^(struct |class )?t_(\w+_)?(point|rect)(_[23]d)?$")
MEASURE = re.compile(r"(^|_)(x|y|top|left|right|bottom|row|column|width|height|pitch)(_|$)")
SCREEN = {480, 600, 640, 768, 800, 1024, 1280}
#: The kind for a form that costs units of the inliner's budget and that nobody writes for its own sake.
DEVICE = "device for the inliner"
REPEATED = "argument like the default"
#: One of these that nobody reads and of which the source says so.
SAID = "only set, with the heading"
#: The kind for what clang warns of, and the warnings that point to a mistake: ours, or one of the game that wants a remark.
#: Left out are the habits of the time (signs, widths, unread parameters) and what has a kind of its own (assignment, comma).
WARNING = "warning of clang"
WARNINGS = ("uninitialized", "sometimes-uninitialized", "conditional-uninitialized", "unsequenced", "parentheses",
            "logical-op-parentheses", "bitwise-op-parentheses", "shift-op-parentheses", "shadow", "overloaded-virtual",
            "implicit-fallthrough", "return-stack-address", "dangling", "enum-compare", "tautological-compare", "self-assign",
            "constant-conversion", "string-compare", "string-plus-int", "sizeof-pointer-memaccess", "memset-transposed-args",
            "unreachable-code", "delete-non-virtual-dtor", "array-bounds", "division-by-zero", "shift-count-overflow",
            "for-loop-analysis", "infinite-recursion")
#: One more that clang does not know: a division of whole numbers whose result becomes a float, when the fraction is gone.
REAL = (T.FLOAT, T.DOUBLE)
CASTS = (K.CXX_STATIC_CAST_EXPR, K.CSTYLE_CAST_EXPR, K.CXX_FUNCTIONAL_CAST_EXPR)
FUNCTIONS = (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.CONVERSION_FUNCTION, K.FUNCTION_TEMPLATE)
#: The statements that have others inside, and expressions whose result is what they do.
NESTED = {K.IF_STMT, K.FOR_STMT, K.WHILE_STMT, K.DO_STMT, K.SWITCH_STMT, K.COMPOUND_STMT, K.CXX_TRY_STMT, K.CASE_STMT, K.DEFAULT_STMT,
          K.LABEL_STMT}
NO_EFFECT = {K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.INTEGER_LITERAL, K.CXX_BOOL_LITERAL_EXPR, K.FLOATING_LITERAL, K.STRING_LITERAL,
             K.CHARACTER_LITERAL, K.ARRAY_SUBSCRIPT_EXPR, K.CXX_STATIC_CAST_EXPR, K.CSTYLE_CAST_EXPR, K.CXX_FUNCTIONAL_CAST_EXPR}


@cache
def texts() -> dict[Path, str]:
    return {path: path.read_text("latin-1") for folder in FOLDERS for path in folder.iterdir() if path.suffix in (".cpp", ".h")}


@cache
def included(path: Path) -> tuple[Path, ...]:
    # resource.h lives beside the source files of the editor.
    return tuple(header for name in cc.INCLUDE.findall(texts()[path]) for folder in FOLDERS if (header := folder / name) in texts())


@cache
def closure(path: Path) -> list[Path]:
    """The image's own headers that a file reaches, in the order in which they are met."""
    found, open_ = {}, [path]
    while open_:
        for header in included(open_.pop()):
            if header not in found:
                found[header] = None
                open_.append(header)
    return list(found)


@cache
def units() -> dict[str, Path]:
    """One unit per source. Twelve further objects in the editor compile stdafx.cpp for the same initializer."""
    names = {}
    for unit, row in sources().items():
        if row.path in texts() and (row.path not in names or unit == row.path.stem):
            names[row.path] = unit
    return {unit: path for path, unit in names.items()}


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


def destroys(type_) -> bool:
    """The type, or a base of it, has a destructor that somebody wrote."""
    class_ = type_.get_canonical().get_declaration()
    parts = list((class_.specialized_template or class_).get_children()) if type_.get_canonical().kind != T.INVALID else []
    return any(part.kind == K.DESTRUCTOR or part.kind == K.CXX_BASE_SPECIFIER and destroys(part.type) for part in parts)


def leaves_code(cursor, inside: tuple = ()) -> bool:
    """A `new` or a call is in it, also in the body of a function that could be inlined, whose body is out of sight."""
    if cursor.kind == K.CXX_NEW_EXPR:
        return True
    called = cursor.referenced if cursor.kind == K.CALL_EXPR else None
    if cursor.kind == K.CALL_EXPR and called is None and inside:                # what it calls depends on a template
        return True
    if called is not None and called.kind == K.CONSTRUCTOR:             # one the compiler made stands where its class does
        written = called.location != called.semantic_parent.location
        if written and called.get_definition() is None and called.semantic_parent.semantic_parent.spelling != "std":
            return True
    elif called is not None:
        body = (called.specialized_template or called).get_definition()
        if called.is_virtual_method() or body is None or body.hash not in inside and leaves_code(body, (*inside, body.hash)):
            return True
    return any(leaves_code(child, inside) for child in cursor.get_children())


def needless(cursor) -> str | None:
    """Why this cast could go: the value has the type already, or enum_operators.h has a function for the step."""
    inner = [strip(child) for child in cursor.get_children() if child.kind.is_expression()]
    if not inner:
        return None
    source, target = inner[-1], cursor.type
    a, b = pointee(source.type) or source.type, pointee(target) or target
    if source.kind == K.CALL_EXPR and source.referenced and source.referenced.kind in (K.CONVERSION_FUNCTION, K.CONSTRUCTOR):
        return None                                               # it asks for the conversion of a class, or for its base
    if bare(a) == bare(b) and a.is_const_qualified() >= b.is_const_qualified() and (pointee(source.type) is None) == (pointee(target) is None):
        return "same type"
    if is_enum(target) and source.kind == K.BINARY_OPERATOR and source.binary_operator.name in ("Add", "Sub"):
        if any(bare(strip(part).type) == bare(target) for part in source.get_children()):
            return "step of an enum"
    return None


def repeated(call, text) -> list:
    """The last arguments of a call that say what the parameter has as its default already; text gives the source of a cursor."""
    called = call.referenced and call.referenced.canonical                          # the declaration in the class, not the body
    if called is None or not called.location.file or not Path(called.location.file.name).is_relative_to(ROOT):
        return []
    found = []
    for argument, parameter in reversed(list(zip(call.get_arguments(), called.get_arguments()))):
        value = argument and text(argument)
        if value:                                                                   # otherwise it is left out already
            words = [token.spelling for token in parameter.get_tokens()]
            if "=" not in words or "".join(words[words.index("=") + 1:]) != "".join(value.split()):
                break
            found.insert(0, argument)
    # `t_type name()` declares a function.
    return found[1:] if called.kind == K.CONSTRUCTOR and len(found) == len(list(call.get_arguments())) else found


def own(file: str) -> bool:
    """A file of this project, of whichever program."""
    return any(Path(file).is_relative_to(ROOT / folder) for folder in ("src", "include"))


def outside(cursor) -> bool:
    """Declared by Windows or by a library."""
    named = cursor.referenced if cursor is not None else None
    if not named or not named.location.file:
        return False
    path = Path(named.location.file.name)
    return path not in texts() and (image.IS_GAME or not path.is_relative_to(ROOT / "include/game"))


def demanded(cursor, above) -> bool:
    """A function or a field of Windows or of a library stands on one side of this cast and has the type of its own."""
    chain = [parent for parent in reversed(above) if parent.kind not in THROUGH]
    parent, source = chain[0] if chain else None, strip(list(cursor.get_children())[-1])
    if parent is not None and parent.kind == K.BINARY_OPERATOR and parent.binary_operator.name == "Assign":
        parent = strip(next(iter(parent.get_children())))
    while source.kind == K.ARRAY_SUBSCRIPT_EXPR:
        source = strip(next(iter(source.get_children())))
    return any(side is not None and side.kind in (K.CALL_EXPR, K.MEMBER_REF_EXPR) and outside(side) for side in (parent, source))


class Scan:
    def __init__(self, unit: str):
        self.files = {str(path): path for path in owners()[unit]}
        self.sites, self.records, self.locals, self.around, self.inherited = {}, [], {}, {}, {}
        self.lines = {name: texts()[path].split("\n") for name, path in self.files.items()}
        source = units()[unit]
        self.unit = clang.parse(source, texts() if image.IS_GAME else dependencies(source), WARNINGS)
        for cursor in self.unit.cursor.get_children():
            if cursor.location.file and cursor.location.file.name in self.files:
                self.walk(cursor, [])
        for variable, function, reads, values in self.locals.values():
            if not reads:
                self.only_set(variable, function, values)
        for found in self.unit.diagnostics:
            if found.severity == cindex.Diagnostic.Warning and "result of an assignment" not in found.spelling:
                self.site(WARNING, found.option.removeprefix("-W"), found)

    def text(self, cursor) -> str:
        """The source between the ends of a cursor."""
        start, end = cursor.extent.start, cursor.extent.end
        if start.file is None or start.file.name not in self.files or end.file is None or end.file.name != start.file.name:
            return ""
        return texts()[self.files[start.file.name]].encode("latin-1")[start.offset:end.offset].decode("latin-1")

    def site(self, kind: str, detail: str, cursor, note: str = "") -> None:
        place = cursor.location if cursor.location.file or kind == WARNING else cursor.extent.start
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
        self.cast(cursor)
        if why := needless(cursor):
            self.site("needless cast", why, cursor)

    def cxx_reinterpret_cast_expr(self, cursor, above):
        source = strip(list(cursor.get_children())[-1])
        if bare(source.type) == "void *" and pointee(cursor.type):
            self.site("reinterpret_cast", "from void*", cursor)
        elif not demanded(cursor, above):
            self.site("reinterpret_cast", "to char*" if bare(cursor.type) in ("char *", "unsigned char *") else "other", cursor)

    def cxx_const_cast_expr(self, cursor, above):
        self.site("const_cast", "", cursor)

    def cstyle_cast_expr(self, cursor, above):
        if cursor.extent.start.file and self.text(cursor).startswith("("):
            self.site("C cast", bare(cursor.type), cursor)

    def cxx_functional_cast_expr(self, cursor, above):
        self.cast(cursor)
        if (is_enum(cursor.type) or cursor.type.get_canonical().kind in NUMBERS) and (why := needless(cursor)):
            self.site("needless cast", why, cursor)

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

    @staticmethod
    def is_count(cursor) -> bool:
        """An enumerator that serves as a number: a size, or one of an enum without a name."""
        named = cursor.referenced if cursor.kind == K.DECL_REF_EXPR else None
        return bool(named and named.kind == K.ENUM_CONSTANT_DECL
                    and (re.search(r"count|size|max|min", named.spelling) or named.semantic_parent.is_anonymous()))

    # an int that meets the values of an enum: `debt` asks over all units whether it is always the same enum
    #
    #   if (data.direction == k_north)   t_combat_path_data::direction   k_north
    #   turn(k_north)                    turn(angle)                     k_north      the parameter of the declaration
    #   return m_direction;              get()                           m_direction  the result
    #   t_direction(data.direction)      t_combat_path_data::direction   t_direction  not for a local: what a file gives is a number first

    def enum(self, value) -> str:
        """The enum of an expression or of an enumerator, "" for one without a name and for a count."""
        value = strip(value)
        if not is_enum(value.type) or self.is_count(value):
            return ""
        declared = value.type.get_canonical().get_declaration()
        return "" if declared.is_anonymous() or not declared.spelling else self.scope(declared)

    @staticmethod
    def thing(cursor):
        """What an expression names: a variable, a member, a parameter, or the function that it calls; for an element the whole."""
        cursor = strip(cursor)
        while cursor.kind == K.ARRAY_SUBSCRIPT_EXPR or cursor.kind == K.CALL_EXPR and cursor.spelling == "operator[]" and outside(cursor):
            cursor = strip(next(iter(cursor.get_children())))
        if cursor.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.CALL_EXPR) and (named := cursor.referenced):
            return named.canonical if named.kind in FUNCTIONS else named
        return None

    def describe(self, named) -> tuple[str, str, str] | None:
        """(what it is, its name with what stands around it, the decorated name that would prove its type)"""
        name, function = self.scope(named), named.semantic_parent
        if named.kind == K.PARM_DECL and function is not None and function.kind in FUNCTIONS:
            return "parameter", f"{self.scope(function)}({named.spelling})", function.mangled_name
        if named.kind == K.FIELD_DECL:
            return "bit field" if named.is_bitfield() else "member", name, ""
        if named.kind == K.VAR_DECL and function.kind in FUNCTIONS:
            return "local", f"{self.scope(function)}/{named.spelling}", ""
        if named.kind == K.VAR_DECL and not named.type.is_const_qualified():        # a constant is a count or a bound with a name
            return "variable", name, ""
        if named.kind in (K.FUNCTION_DECL, K.CXX_METHOD) and named.specialized_template is None:
            return "result", f"{name}()", named.mangled_name
        return None

    def meets(self, named, type_, value, place) -> None:
        """`value` is an expression, or the name of the enum. `type_` is that of the expression, which for an element is not that of the
        name."""
        type_ = pointee(type_) or type_.get_canonical()
        if named is None or type_.kind not in INTEGERS or not named.location.file or not own(named.location.file.name) \
                or not (enum := value if isinstance(value, str) else self.enum(value)) or (what := self.describe(named)) is None:
            return
        at, declared, (detail, name, proof) = place.location if place.location.file else place.extent.start, named.location, what
        if at.file and at.file.name in self.files:
            self.records.append(("meets", detail, json.dumps([name, bare(type_), enum, proof, f"{Path(at.file.name).name}:{at.line}"]),
                                 str(Path(declared.file.name).relative_to(ROOT)), declared.line))

    def remark(self, declared) -> None:
        """`int m_type; // a t_adventure_event_type`: `debt` knows which of the words is an enum."""
        lines = self.lines.get(declared.location.file.name)
        comment = lines[declared.location.line - 1].partition("//")[2] if lines else ""
        words = sorted(set(re.findall(r"\b[tk]_\w+(?:::\w+)*", comment)))
        if words and declared.type.get_canonical().kind in INTEGERS and (what := self.describe(declared)) is not None:
            detail, name, proof = what
            self.record("remark", detail, json.dumps([name, bare(declared.type), words, proof]), declared)

    def cast(self, cursor) -> None:
        inner = [child for child in cursor.get_children() if child.kind.is_expression()]
        if is_enum(cursor.type) and inner and (named := self.thing(inner[-1])) is not None and named.kind != K.VAR_DECL:
            self.meets(named, strip(inner[-1]).type, self.scope(cursor.type.get_canonical().get_declaration()), cursor)

    def return_stmt(self, cursor, above):
        function = next((parent for parent in reversed(above) if parent.kind in FUNCTIONS), None)
        if function is not None and (value := next(iter(cursor.get_children()), None)) is not None:
            self.meets(function.canonical, function.result_type, value, cursor)

    def binary_operator(self, cursor, above):
        name, sides = cursor.binary_operator.name, [strip(child) for child in cursor.get_children()]
        if name == "Div" and cursor.type.get_canonical().kind not in REAL:
            around = list(takewhile(lambda parent: parent.kind in (*THROUGH, *CASTS), reversed(above)))
            if any(parent.type.get_canonical().kind in REAL for parent in around):
                self.site(WARNING, "integer-division", cursor)
        if name in COMPARE or name == "Assign":
            self.meets(self.thing(sides[0]), sides[0].type, sides[1], cursor)
        if name in COMPARE:
            self.meets(self.thing(sides[1]), sides[1].type, sides[0], cursor)
        if name == "Assign" and sides[0].kind == K.MEMBER_REF_EXPR and self.text(sides[0]) == self.text(sides[1]):
            self.site(DEVICE, "self-assignment", cursor)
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
        if switch and value:
            subject = strip(next(iter(switch.get_children())))
            self.meets(self.thing(subject), subject.type, value, cursor)
            if strip(value).kind == K.INTEGER_LITERAL and is_enum(subject.type):
                self.site("number for an enum", "case", cursor)

    def integer_literal(self, cursor, above):
        # A literal may be wider in clang's text (0L for 0). Read just its token in the original.
        token = next(cpp_tokens.tokens(self.text(cursor)), None)
        if token is None or token.kind != "number" or (value := int(re.sub(r"[uUlL]+$|i64$", "", token.text), 0)) < 3:
            return
        detail = self.meaning(cursor, value, above)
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
                    self.site("bare number", detail, cursor)
                return
            if parent.kind == K.FIELD_DECL:
                self.site("bare number", "bit field" if parent.is_bitfield() else "array size", cursor)
                return
        self.site("bare number", detail, cursor)

    @staticmethod
    def meaning(cursor, value: int, above) -> str:
        """What the expression or the variable around a number says about it."""
        found, inner = "in code", cursor
        for parent in reversed(above):
            if parent.kind in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR):
                names = [strip(part).spelling for part in parent.get_children() if part != inner]
                if parent.binary_operator.name in COMPARE and any(name.endswith("version") for name in names):
                    return "file version"
                if any(map(MEASURE.search, names)):
                    found = "geometry"
            elif parent.kind == K.CALL_EXPR:
                if parent.spelling == "get_font":
                    return "font size"
                if parent.spelling.startswith("t_pixel_"):
                    return "color"
                class_ = parent.referenced.semantic_parent.spelling if parent.referenced else ""
                if GEOMETRY.match(class_) or GEOMETRY.match(bare(parent.type)):
                    found = "geometry"
            elif parent.kind == K.VAR_DECL and MEASURE.search(parent.spelling):
                found = "geometry"
            if not parent.kind.is_expression():
                break
            inner = parent
        return "screen size" if value in SCREEN and found == "geometry" else found

    # control flow ---------------------------------------------------------------------------------------------------

    def goto_stmt(self, cursor, above):
        self.site("goto", "", cursor)

    def compound_stmt(self, cursor, above):
        inside = list(cursor.get_children())
        if above and above[-1].kind == K.COMPOUND_STMT:
            self.site("bare block", "", cursor)
        elif above and above[-1].kind in (K.IF_STMT, K.FOR_STMT, K.WHILE_STMT) and len(inside) == 1:
            self.braces(cursor, inside[0], above[-1])
        for child in inside:
            self.statement(child)

    # what only costs something --------------------------------------------------------------------------------------

    def braces(self, block, only, owner) -> None:
        """One simple statement in braces, where neither it nor the head of its `if` or loop needs a second line."""
        text = self.text(block)
        if only.kind in NESTED or only.kind == K.DECL_STMT or not text or "//" in text or text.count("\n") > 2:
            return
        first = next(iter(owner.get_children()))
        head = owner.extent.start.line if first.extent.end.line >= block.extent.start.line else first.extent.end.line
        if owner.extent.start.line == head or first.extent.start.line == head:
            self.site(DEVICE, "braces around one statement", block, self.text(only).split("\n")[0] + ";")

    def statement(self, cursor) -> None:
        inner, text = strip(cursor), self.text(cursor)
        if not cursor.kind.is_expression() or not text or re.match(r"assert\b", text):
            return
        if inner.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and "(" in text:       # a call that clang could not resolve
            return
        idle = inner.kind in NO_EFFECT or (inner.kind == K.UNARY_OPERATOR and "++" not in text and "--" not in text)
        if idle or (inner.kind == K.BINARY_OPERATOR and inner.binary_operator.name not in ("Assign", "Comma")):
            self.site(DEVICE, "no effect", cursor)

    def paren_expr(self, cursor, above):
        """Parentheses around all of a result, a value or a condition; `while ((x = f()))` says that the = is meant."""
        parent = next((outer for outer in reversed(above) if outer.kind != K.UNEXPOSED_EXPR), None)
        if parent is None or not self.text(cursor).startswith("("):
            return
        inner = strip(cursor)
        if inner.kind == K.BINARY_OPERATOR and inner.binary_operator.name == "Assign":
            return
        whole = parent.kind in (K.RETURN_STMT, K.IF_STMT, K.WHILE_STMT, K.VAR_DECL, K.PAREN_EXPR, K.COMPOUND_STMT)
        if parent.kind == K.BINARY_OPERATOR and parent.binary_operator.name == "Assign":
            whole = list(parent.get_children())[1].extent == cursor.extent
        if whole:
            self.site(DEVICE, "parentheses", cursor)

    def decl_ref_expr(self, cursor, above):
        variable = cursor.referenced
        if variable is None or variable.kind != K.VAR_DECL or (found := self.locals.get(variable.hash)) is None:
            return
        parent = next((outer for outer in reversed(above) if outer.kind not in THROUGH), None)
        if parent is not None and parent.kind == K.BINARY_OPERATOR and parent.binary_operator.name == "Assign":
            target, value = parent.get_children()
            if strip(target) == cursor and above[-2 if above[-1] == parent else -3].kind in NESTED:
                if self.text(target) == self.text(value):
                    self.site(DEVICE, "self-assignment", parent)
                found[3].append(value)
                return
        found[2].append(cursor)

    def only_set(self, variable, function, values: list) -> None:
        """A local that nothing reads and that leaves nothing in the code. A `new` and the call of a function whose body is out of
        sight stay there and prove the statement; an object with a value and a destructor can be there for what that does at the end."""
        lines, at = self.lines[variable.location.file.name], variable.location.line - 1
        said = lines[at]
        while at and lines[at - 1].strip().startswith("//"):
            at -= 1
            said += lines[at]
        code = re.sub(r'"(\\.|[^"\\\n])*"|//[^\n]*', "", self.text(function))
        # An assert is empty here, and clang drops what it cannot resolve: the name in the text without a place in the tree.
        seen = sum(1 + len(reads) + len(sets) for other, body, reads, sets in self.locals.values()
                   if other.spelling == variable.spelling and body == function)
        guard = (variable.type.get_canonical().kind == T.RECORD and not bare(variable.type).startswith("std::")
                 and re.search(r"[(=]", self.text(variable)) is not None and destroys(variable.type))
        if guard or any(map(leaves_code, [variable, *values])):
            return
        if len(re.findall(rf"(?<![.\w])(?<!->){variable.spelling}\b", code)) > seen:
            return
        self.site(DEVICE, SAID if "Dead in retail" in said else "only set", variable)
        self.record("unread", self.around[variable.hash], variable.spelling, variable)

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
            operand = next(iter(inside[0].get_children()), None)
            plain = operand is not None and (to := pointee(strip(operand).type)) and to.get_canonical().kind in NUMBERS
            if what and not plain and re.fullmatch(rf"{re.escape(what)}\s*(!=\s*(0|NULL))?", self.text(parts[0])):
                self.site("compiler expansion", "check before delete", cursor)

    def member_ref_expr(self, cursor, above):
        if cursor.spelling.startswith("~"):
            self.site("compiler expansion", "destructor call", cursor)

    def call_expr(self, cursor, above):
        if (called := cursor.referenced) and called.kind in FUNCTIONS and called.spelling != "operator[]":
            for parameter, argument in zip(called.canonical.get_arguments(), cursor.get_arguments()):
                if argument is not None:
                    self.meets(parameter, parameter.type, argument, argument)
        if repeated(cursor, self.text):
            self.site(REPEATED, cursor.spelling, cursor)
        if cursor.spelling in ("operator new", "operator delete"):
            self.site("compiler expansion", cursor.spelling, cursor)

    def constructor(self, cursor, above):
        self.function(cursor, above)
        children = list(cursor.get_children())
        for member, value in zip(children, children[1:]):
            if member.kind == K.MEMBER_REF and value.kind.is_expression() and member.referenced:
                self.meets(member.referenced, member.referenced.type, value, value)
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
            if parent.kind == K.NAMESPACE or not parent.is_anonymous():     # the members of a union without a name are those of its class
                names.append(parent.spelling if not parent.is_anonymous() else "-")
            parent = parent.semantic_parent
        return "::".join(reversed(names))

    def tokens(self, text: str) -> str:
        return " ".join(cpp_tokens.code_tokens(text))

    def class_decl(self, cursor, above):
        if cursor.is_definition() and cursor.spelling and not cursor.is_anonymous():
            tokens = self.tokens(self.text(cursor))
            # clang.message_maps adds this nested class to qualify member pointers in MFC macros.
            if not image.IS_GAME and cursor.spelling == "_MessageMapOwner" and tokens.startswith("BEGIN_MESSAGE_MAP ("):
                return
            name = self.scope(cursor).removesuffix(cursor.spelling) + cursor.displayname
            self.record("class", name, tokens, cursor)
            if (size := cursor.type.get_size()) > 0:                    # not a template
                self.record("size", name, json.dumps([size, cursor.extent.end.line, self.places(cursor)]), cursor)

    struct_decl = class_template = class_decl

    def places(self, class_) -> list[tuple[int, str, str]]:
        """(offset, type, name) of the bases and members, as they lie in memory. The bases only where they fill it up to the first
        member: a table of the class's own, an empty base and a virtual one lie otherwise."""
        bases, members, end = [], [], 0
        for child in class_.get_children():
            if child.kind == K.CXX_BASE_SPECIFIER:
                bases.append((end, bare(child.type), ""))
                end += child.type.get_size()
            elif child.kind == K.FIELD_DECL and not child.is_bitfield() and (at := child.get_field_offsetof()) >= 0:
                members.append((at // 8, bare(child.type), child.spelling))
        return bases * bool(members and members[0][0] == end) + members

    def enum_decl(self, cursor, above):
        values = [(child.spelling, child.enum_value) for child in cursor.get_children() if child.kind == K.ENUM_CONSTANT_DECL]
        if values:
            self.record("enum", self.scope(cursor) if not cursor.is_anonymous() else "-", json.dumps(values), cursor)
            if cursor.is_anonymous():
                first = next(child for child in cursor.get_children() if child.kind == K.ENUM_CONSTANT_DECL)
                self.record("enum without a name", self.scope(first).rpartition("::")[0], "", cursor)

    def function(self, cursor, above):
        body = next((child for child in cursor.get_children() if child.kind == K.COMPOUND_STMT), None)
        in_source = cursor.location.file.name.endswith(".cpp")
        if library := self.library(cursor):
            self.record("library", self.scope(cursor), library, cursor)
        if body is not None:
            self.record("function", self.scope(cursor), self.tokens(self.text(body)), cursor)
        elif cursor.kind == K.FUNCTION_DECL and in_source and cursor.linkage == cindex.LinkageKind.EXTERNAL:
            self.record("declared in a source", self.scope(cursor), self.tokens(self.text(cursor)), cursor)
        if not cursor.is_definition():
            self.record("declared function", self.scope(cursor), "", cursor)
        if cursor.kind == K.CXX_METHOD and cursor.is_virtual_method():
            self.record("virtual", self.scope(cursor), "", cursor)

    function_decl = destructor = function_template = function

    def library(self, function) -> str:
        """The class of Windows or of a library that declares a function of this name in front of ours, or the library's header."""
        if function.kind == K.CXX_METHOD:
            return self.members(function.semantic_parent).get(function.spelling, "")
        first = function.canonical.location.file
        if function.kind != K.FUNCTION_DECL or not first or own(first.name):
            return ""
        for argument in function.get_arguments():               # clang.PATCHES declares functions of ours in front of a template
            declared = (pointee(argument.type) or argument.type.get_canonical()).get_declaration().get_definition()
            if declared is not None and declared.location.file and own(declared.location.file.name):
                return ""
        return Path(first.name).name

    def members(self, class_) -> dict[str, str]:
        """Function -> the outermost class of a library that has it, over all bases of this class."""
        if class_.hash not in self.inherited:
            self.inherited[class_.hash] = found = {}
            for child in class_.get_children():
                if child.kind == K.CXX_BASE_SPECIFIER:
                    base = child.type.get_canonical().get_declaration()
                    base = (base.specialized_template or base).get_definition()
                    if base is not None and base.location.file:
                        if not own(base.location.file.name):
                            found.update({part.spelling: base.spelling for part in base.get_children() if part.kind == K.CXX_METHOD})
                        found.update(self.members(base))
        return self.inherited[class_.hash]

    def storage(self, cursor, above):
        self.remark(cursor)
        if cursor.type.is_volatile_qualified():
            self.site(DEVICE, "volatile", cursor)
        if cursor.storage_class == cindex.StorageClass.REGISTER:
            self.site(DEVICE, "register", cursor)

    def parm_decl(self, cursor, above):
        self.storage(cursor, above)
        if default := next((child for child in cursor.get_children() if child.kind.is_expression()), None):
            self.meets(cursor, cursor.type, default, cursor)

    def field_decl(self, cursor, above):
        self.storage(cursor, above)
        if cursor.spelling:
            self.record("member", self.scope(cursor), "", cursor)

    def var_decl(self, cursor, above):
        self.storage(cursor, above)
        inside = any(parent.kind == K.COMPOUND_STMT for parent in above)
        start = next((child for child in cursor.get_children() if child.kind.is_expression()), None)
        if not inside:
            self.record("variable" if cursor.storage_class != cindex.StorageClass.EXTERN or start is not None else "declared variable",
                        self.scope(cursor), "", cursor)
        if inside and cursor.spelling and above[-1].kind != K.CXX_CATCH_STMT and cursor.storage_class not in (cindex.StorageClass.STATIC, cindex.StorageClass.EXTERN):
            owner = next(parent for parent in above if parent.kind == K.COMPOUND_STMT)
            self.locals[cursor.hash] = (cursor, owner, [], [])
            self.around[cursor.hash] = next((self.scope(parent) for parent in reversed(above) if parent.kind in FUNCTIONS), "")
        if start is not None:
            self.meets(cursor, cursor.type, start, cursor)
        in_source = cursor.location.file.name.endswith(".cpp")
        if cursor.storage_class == cindex.StorageClass.EXTERN and in_source and start is None:
            self.record("declared in a source", self.scope(cursor), self.tokens(self.text(cursor)), cursor)
        elif start is not None and start.kind == K.INIT_LIST_EXPR and cursor.type.get_canonical().kind == T.CONSTANTARRAY:
            if len(list(start.get_children())) >= 4:
                self.record("table", self.scope(cursor), self.tokens(self.text(start)), cursor)
        elif not inside and cursor.type.is_const_qualified() and cursor.semantic_parent.kind in (K.TRANSLATION_UNIT, K.NAMESPACE):
            text = self.tokens(self.text(cursor))
            self.record("constant", self.scope(cursor), text[text.find(cursor.spelling) + len(cursor.spelling):].strip(), cursor)


@cache
def programs(*files: str) -> list[bytes]:
    """What the facts of every unit depend on. The caller names its own files."""
    return [*(Path(file).read_bytes() for file in (*files, __file__, cpp_tokens.__file__)), *clang.surroundings(*FOLDERS)]


@lru_cache(maxsize=1)
def dependencies(source: Path) -> dict[Path, str]:
    """Inputs to the key and the following parse. Shared headers can change an editor expression without owning a finding."""
    if image.IS_GAME:
        return {path: texts()[path] for path in (source, *closure(source))}
    return cc.project_texts(source)


def key(unit: str, *files: str) -> str:
    """Everything that the facts of a unit come from."""
    reached = dependencies(units()[unit])
    names = [" ".join(str(path.relative_to(ROOT)) for path in paths).encode() for paths in (owners()[unit], reached)]
    return shared.digest([*programs(*files), *names, *(text.encode("latin-1") for text in reached.values())])


def read(unit: str) -> dict:
    return shared.kept("debt", unit, key(unit), lambda: facts(unit))


def facts(unit: str) -> dict:
    scan = Scan(unit)
    errors = [f"{Path(d.location.file.name).name if d.location.file else '-'}:{d.location.line}: {d.spelling}"
              for d in scan.unit.diagnostics if d.severity >= cindex.Diagnostic.Error]
    return {"sites": list(scan.sites.values()), "records": scan.records, "errors": errors}


def every(names: list[str]) -> dict[str, dict]:
    clang.mirror()
    shared.folder("debt")               # asked once, and not by every process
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
