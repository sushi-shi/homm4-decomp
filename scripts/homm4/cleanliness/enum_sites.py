"""homm4.cleanliness.enum_sites - where every named and every bare whole number of the source goes, for `homm4 enums --by-value`.

    src/ and include/ of this image  --libclang-->   build/shared/values/     names: enumerators, constants, macros with their values
                                                                              uses and numbers: value, place, role, destination
                                                                              fed: the enumerations whose variables go there
                                                                              joins: two destinations that are one quantity

The editor's facts include the files of the game that it compiles. A header is read with the first unit that includes it. A number counts
where somebody wrote it, also in an assert or as the argument of a macro.

The destination is a declaration, not a word: the member, parameter, result, variable or array that the value meets. The role says how:

    switch, compare, limit       a case, `==` and `!=`, an order
    store, argument, return      assigned or initialized, passed, returned
    mask, table, cast            `x & N`, the column of an initializer, `t_enum(N)`
    index, bound, length         of an array: a[N]; the end of a loop over a; the number of its elements
    others                       no destination that could be a kind of thing: OTHERS says what it is

Two names of one quantity are joined: a getter and its member, a parameter and the only member that takes it, a function and the one that
it overrides. A local that is a copy of one thing counts as this thing.
"""
from __future__ import annotations

import ctypes
import re
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from functools import cache
from pathlib import Path

from clang import cindex
from clang.cindex import CursorKind as K
from clang.cindex import TypeKind as T

from homm4.cleanliness import scan
from homm4.core import clang, shared
from homm4.core.project import ROOT, sources

CASTS = (*scan.CASTS, K.CXX_REINTERPRET_CAST_EXPR, K.CXX_CONST_CAST_EXPR)
CLEAR = (*scan.THROUGH, *CASTS)
BINARY = (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR)
STORAGE = (K.VAR_DECL, K.FIELD_DECL, K.PARM_DECL)
WHOLE = scan.INTEGERS | {T.ENUM, T.ULONGLONG}
ARRAYS = (T.CONSTANTARRAY, T.INCOMPLETEARRAY, T.VARIABLEARRAY, T.DEPENDENTSIZEDARRAY)
GUARDS = (K.FOR_STMT, K.WHILE_STMT, K.DO_STMT, K.IF_STMT)
STEPS = {"AddAssign", "SubAssign", "MulAssign", "DivAssign", "RemAssign", "ShlAssign", "ShrAssign"}
ARITHMETIC = {"Add", "Sub", "Mul", "Div", "Rem", "Shl", "Shr"}
STORES = {"Assign", "OrAssign", "AndAssign", "XorAssign"}
ORDER = {"LT": "GT", "GT": "LT", "LE": "GE", "GE": "LE"}
#: The functions of a container of the library that take an index or a key, and those that take an element.
INDEXED = {"operator[]", "at", "test", "set", "reset", "flip", "find", "count", "erase", "insert", "lower_bound"}
ELEMENT = {"push_back", "push_front", "push"}
#: The functions that give the object itself or one of its elements.
INSIDE = {"operator[]", "operator*", "operator->", "at", "front", "back", "top", "get", "begin"}
#: The roles of a value that is no kind of thing, or of which nothing says so.
OTHERS = {
    "sign test": "`x < 0`, `x >= 0`, `x > 0`, and the same with -1: whether there is something",
    "loop start": "`for (i = 0; ...)`, `for (spell = t_spell(0); ...)`: the first of all, whatever it is",
    "arithmetic": "an operand of a calculation",
    "bits": "a mask or a flag without a name: the number shows the bits",
    "bool": "0 or 1 where a bool is wanted",
    "null": "a pointer",
    "real": "becomes a float",
    "size": "the elements of a `new`",
    "bit width": "of a member",
    "template argument": "part of a type",
    "definition": "the value of a name",
    "stream": "goes through << or >>",
    "expression": "meets a calculation or something without a name",
}
NUMBER = re.compile(rb"\d\w*")
WORD = re.compile(rb"[A-Za-z_]\w*")
#: What stands behind the name of an array in a destination: its dimension, and LENGTH for the number of its elements.
#: Behind the name of a table that has rows without a type stands the column, `{1}`.
DIMENSION, LENGTH = "\t[]", "\t#"
UNKNOWN = "?"


def parsed(text: str) -> int | None:
    digits = re.sub(r"[uUlL]+$|i64$", "", text)
    try:
        return int(digits, 8 if re.fullmatch(r"0\d+", digits) else 0)
    except ValueError:
        return None


@cache
def overridden():
    lib = cindex.conf.lib
    lib.clang_getOverriddenCursors.argtypes = [cindex.Cursor, ctypes.POINTER(ctypes.POINTER(cindex.Cursor)), ctypes.POINTER(ctypes.c_uint)]
    lib.clang_getOverriddenCursors.restype = None
    lib.clang_disposeOverriddenCursors.argtypes = [ctypes.POINTER(cindex.Cursor)]
    lib.clang_disposeOverriddenCursors.restype = None
    return lib


def root(function):
    """The function of ours that this one overrides first; of a template the template."""
    function = function.specialized_template or function
    while function.kind == K.CXX_METHOD:
        found, count = ctypes.POINTER(cindex.Cursor)(), ctypes.c_uint()
        overridden().clang_getOverriddenCursors(function, ctypes.byref(found), ctypes.byref(count))
        if not count.value:
            break
        base = cindex.Cursor.from_buffer_copy(found[0])
        base._tu = function._tu
        overridden().clang_disposeOverriddenCursors(found)
        if not mine(base):
            break
        function = base
    return function


def mine(cursor) -> bool:
    return cursor.location.file is not None and scan.own(cursor.location.file.name)


def outside(name: str) -> str:
    return str(Path(name).relative_to(ROOT)) if scan.own(name) else Path(name).name.lower()


def parameters(function) -> list:
    """Of a template, too."""
    return [child for child in function.get_children() if child.kind == K.PARM_DECL]


def element(type_):
    """What is left of a type without its arrays, pointers and references."""
    type_ = type_.get_canonical()
    while type_.kind in ARRAYS or type_.kind in (T.POINTER, T.LVALUEREFERENCE):
        type_ = (type_.get_array_element_type() if type_.kind in ARRAYS else type_.get_pointee()).get_canonical()
    return type_


def operands(call) -> tuple[object, list]:
    """(the object of a call or None, its arguments)"""
    target, inside, found, called = call.referenced, None, [], False
    member = target is not None and target.kind in (K.CXX_METHOD, K.CONVERSION_FUNCTION) and not target.is_static_method()
    for child in call.get_children():
        inner = scan.strip(child)
        if not called and target is not None and inner.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and inner.referenced == target:
            called = True
            if inner.kind == K.MEMBER_REF_EXPR:
                inside = next((part for part in inner.get_children() if part.kind.is_expression()), None)
                member = False
        elif child.kind.is_expression() and child.extent.start.line:
            found.append(child)
    if member and found:                                            # a[b], a << b: the object stands in front
        inside = found.pop(0)
    return inside, found


class Sites:
    def __init__(self, source: Path, texts: dict[Path, str], files: list[Path]):
        self.files = {str(path): str(path.relative_to(ROOT)) for path in files}
        self.data = {str(path): texts[path].encode("latin-1") for path in files}
        self.names, self.shown, self.uses, self.numbers, self.expansions = {}, {}, [], [], {}
        self.flows, self.given, self.results = defaultdict(set), defaultdict(set), defaultdict(set)
        self.counted, self.subscripts, self.limits, self.keys, self.fed = set(), defaultdict(list), [], {}, defaultdict(set)
        self.unit = clang.parse(source, texts, assertions=True, macros=True)
        for cursor in self.unit.cursor.get_children():
            if cursor.location.file and cursor.location.file.name in self.files:
                self.walk(cursor, [])
        self.settle()

    # places and names -------------------------------------------------------------------------------------------------

    def place(self, cursor) -> tuple[str, int, int, bool] | None:
        """(file, line, column, inside of an assert)"""
        name, _, line, column = clang.written(cursor.extent.start)
        if name not in self.files:
            return None
        start = cursor.extent.start
        return self.files[name], line, column, self.data[name].startswith(b"assert", start.offset)

    def macro_definition(self, cursor) -> None:
        """A macro of our own with a plain number. What another one gives shows where it is used."""
        words = [token.spelling for token in cursor.get_tokens()][1:]
        if len(words) == 1 and (value := parsed(words[0])) is not None:
            self.macro_name(cursor, value)

    def macro_name(self, definition, value: int) -> str:
        file = outside(definition.location.file.name) if definition.location.file else "compiler"
        name = f"M:{file}:{definition.spelling}"
        self.names.setdefault(name, ["macro", definition.spelling, f"{file}: macros", value, file, definition.location.line])
        return name

    def enum_name(self, enum) -> str:
        """The domain of an enumeration; one without a name is called after its first value, as in `homm4 enums`."""
        key = enum.hash
        if key not in self.keys:
            file = outside(enum.location.file.name) if enum.location.file else "compiler"
            name = scan.Scan.scope(enum)
            if enum.is_anonymous() or not enum.spelling:
                first = next((child for child in enum.get_children() if child.kind == K.ENUM_CONSTANT_DECL), None)
                owner = scan.Scan.scope(first).rpartition("::")[0] if first is not None else ""
                name = f"{owner}{'::' if owner else ''}{{{first.spelling if first is not None else ''}}}"
            self.keys[key] = f"{file}: {name}"
        return self.keys[key]

    def name(self, declared) -> str:
        """An enumerator or a constant, noted once, by its name for clang."""
        usr = declared.get_usr()
        if usr not in self.names or self.names[usr][3] is None:
            file = outside(declared.location.file.name) if declared.location.file else "compiler"
            if declared.kind == K.ENUM_CONSTANT_DECL:
                row = ["enum", declared.spelling, self.enum_name(declared.semantic_parent), declared.enum_value]
            else:
                declared = declared.get_definition() or declared
                value = clang.evaluated(declared)
                local = declared.semantic_parent.kind in scan.FUNCTIONS
                scope = scan.Scan.scope(declared).rpartition("::")[0]
                row = ["local constant" if local else "constant", declared.spelling, f"{file}: constants{' of ' * bool(scope)}{scope}",
                       value if isinstance(value, int) else None]
            self.names[usr] = [*row, file, declared.location.line]
        return usr

    @staticmethod
    def constant(declared) -> bool:
        type_ = declared.type.get_canonical()
        return declared.kind == K.VAR_DECL and type_.is_const_qualified() and type_.kind in WHOLE

    # destinations -----------------------------------------------------------------------------------------------------

    def show(self, key: str, what: str, text: str, type_, function=None) -> str:
        """Notes how a destination is called, its enumeration, and whether it belongs to a library or a template, which take anything."""
        if key not in self.shown:
            last = element(type_)
            whose = "" if function is None else "library" if not mine(function) else "template" * (function.kind == K.FUNCTION_TEMPLATE)
            self.shown[key] = [what, text, self.enum_name(last.get_declaration()) if last.kind == T.ENUM else "", whose]
        return key

    def declared(self, named) -> str:
        """The destination that a variable, a member or a parameter is."""
        if named.kind == K.PARM_DECL:
            function = named.semantic_parent
            if function is None or function.kind not in scan.FUNCTIONS:
                return ""
            number = next((at for at, one in enumerate(parameters(function)) if one == named), None)
            return "" if number is None else self.parameter(function, number)
        text = scan.Scan.scope(named)
        if named.kind == K.FIELD_DECL:
            return self.show(f"F:{named.get_usr()}", "member", text, named.type)
        if named.kind == K.VAR_DECL:
            local = named.semantic_parent.kind in scan.FUNCTIONS
            if local and named.storage_class != cindex.StorageClass.STATIC:
                return self.show(f"L:{named.get_usr()}", "local", text, named.type)
            return self.show(f"F:{named.get_usr()}", "variable", text, named.type)
        return ""

    def parameter(self, function, number: int) -> str:
        function = root(function)
        key = f"P:{function.get_usr()}#{number}"
        if key not in self.shown:
            first = parameters(function.canonical) or parameters(function)
            if number >= len(first):                                                # `...`
                return ""
            self.show(key, "parameter", f"{scan.Scan.scope(function)}({first[number].spelling or f'#{number}'})", first[number].type,
                      function)
        return key

    def result(self, function) -> str:
        function = root(function)
        return self.show(f"R:{function.get_usr()}", "result", f"{scan.Scan.scope(function)}()", function.result_type, function)

    def thing(self, cursor) -> str:
        """What an expression reads or writes. An element counts as its array."""
        while cursor is not None:
            kind, children = cursor.kind, list(cursor.get_children())
            if kind in CLEAR:
                cursor = children[-1] if children else None
            elif kind == K.UNARY_OPERATOR:
                cursor = children[0] if clang.unary(cursor) not in ("!", "-", "~", "?") else None
            elif kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR):
                named = cursor.referenced
                return self.declared(named) if named is not None and named.kind in STORAGE else ""
            elif kind == K.ARRAY_SUBSCRIPT_EXPR:
                cursor = children[0]
            elif kind == K.CALL_EXPR:
                called = cursor.referenced
                if called is None or called.kind not in scan.FUNCTIONS:
                    return ""
                inside, arguments = operands(cursor)
                if called.kind == K.CONSTRUCTOR:
                    cursor = arguments[0] if len(arguments) == 1 else None
                elif inside is not None and (called.kind == K.CONVERSION_FUNCTION or called.spelling in INSIDE):
                    cursor = inside
                else:
                    return self.result(called)
            elif kind in BINARY and cursor.binary_operator.name in ("And", "Or", "Xor"):
                return self.thing(children[0]) or self.thing(children[1])
            elif kind in BINARY and cursor.binary_operator.name in STORES:
                cursor = children[0]
            else:
                return ""
        return ""

    def array(self, cursor) -> str:
        """The dimension that the next index of an expression chooses from: `a` -> a[], `a[i]` -> a[][]."""
        depth, inner = 1, cursor
        while True:
            children = list(inner.get_children())
            if inner.kind in CLEAR and children:
                inner = children[-1]
            elif inner.kind == K.UNARY_OPERATOR and clang.unary(inner) in ("*", "&"):
                depth += 1 if clang.unary(inner) == "*" else -1
                inner = children[0]
            elif inner.kind == K.ARRAY_SUBSCRIPT_EXPR:
                depth, inner = depth + 1, children[0]
            elif inner.kind == K.CALL_EXPR and inner.spelling == "operator[]" and (inside := operands(inner)[0]) is not None:
                depth, inner = depth + 1, inside
            else:
                break
        key = self.thing(inner)
        return key + DIMENSION * max(depth, 1) if key else ""

    def sources(self, cursor) -> set[str]:
        """Everything that a value can come from, `a[]` for an element of a; a number comes from nowhere."""
        inner = cursor
        while inner.kind in CLEAR and (children := list(inner.get_children())):
            inner = children[-1]
        if inner.kind == K.CONDITIONAL_OPERATOR:
            _, one, other = inner.get_children()
            return self.sources(one) | self.sources(other)
        if isinstance(clang.evaluated(inner), int):
            return set()
        return {self.array(inner).removesuffix(DIMENSION) or UNKNOWN}

    # what a value meets -----------------------------------------------------------------------------------------------

    def meets(self, frames: list) -> tuple[str, str, str]:
        """(role, destination, for a limit the order) of the value below the last of these frames (cursor, children, which of them)."""
        column = None                                               # of an initializer: "" for a plain list, else which place in a row
        for at in range(len(frames) - 1, -1, -1):
            parent, children, index = frames[at]
            kind, type_ = parent.kind, parent.type.get_canonical().kind
            if kind in CLEAR:
                if type_ == T.BOOL:
                    return "bool", "", ""
                if type_ in (T.POINTER, T.MEMBERPOINTER):
                    return "null", "", ""
                if type_ in scan.REAL:
                    return "real", "", ""
                if kind in CASTS and type_ == T.ENUM:
                    enum = parent.type.get_canonical().get_declaration()
                    return "cast", self.show(f"E:{enum.get_usr()}", "enumeration", scan.Scan.scope(enum), parent.type), ""
                if kind in CASTS and index != len(children) - 1:
                    return "template argument", "", ""
                continue
            if kind == K.UNARY_OPERATOR and clang.unary(parent) in ("-", "+", "~"):
                continue
            if kind == K.CONDITIONAL_OPERATOR:
                if index == 0:
                    return "bool", "", ""
                continue
            if kind in BINARY:
                operator, other = parent.binary_operator.name, children[1 - index]
                if operator in ARITHMETIC | STEPS:
                    return "arithmetic", "", ""
                if operator in ("LAnd", "LOr"):
                    return "bool", "", ""
                if operator in ("Or", "Xor") or operator == "Comma" and index:
                    continue
                key = self.thing(other)
                if operator in ORDER and other.type.get_canonical().kind not in scan.REAL:
                    return "limit" if key else "expression", key, ORDER[operator] if index == 0 else operator
                role = {"EQ": "compare", "NE": "compare", "And": "mask"}.get(operator) or ("store" if operator in STORES and index else "")
                if operator == "And" and not key:                                   # `k_a & 3`, but not `(i + 4) & 7`
                    if isinstance(clang.evaluated(other), int):
                        continue
                    return "bits", "", ""
                return (role, key, "") if role and key else ("expression", "", "")
            if kind == K.CASE_STMT:
                switch = next((kids for cursor, kids, _ in reversed(frames[:at]) if cursor.kind == K.SWITCH_STMT), None)
                key = self.thing(switch[0]) if switch and index == 0 else ""
                return ("switch", key, "") if key else ("expression", "", "")
            if kind == K.CALL_EXPR:
                return self.passed(parent, children[index])
            if kind == K.RETURN_STMT:
                function = next((cursor for cursor, _, _ in reversed(frames[:at]) if cursor.kind in scan.FUNCTIONS), None)
                return ("return", self.result(function), "") if function is not None else ("expression", "", "")
            if kind == K.ARRAY_SUBSCRIPT_EXPR:
                key = self.array(children[0]) if index == 1 else ""
                return ("index", key, "") if key else ("expression", "", "")
            if kind == K.INIT_LIST_EXPR:
                if type_ == T.RECORD:
                    fields = list(parent.type.get_canonical().get_fields())
                    if index < len(fields):
                        return "table", self.declared(fields[index]), ""
                column = "" if column is None else column or f"\t{{{inner}}}"
                inner = index
                continue
            if kind in STORAGE:
                return self.initialized(parent, children, index, column)
            if kind == K.CONSTRUCTOR and index and children[index - 1].kind == K.MEMBER_REF and children[index - 1].referenced:
                return "store", self.declared(children[index - 1].referenced), ""
            return {K.ENUM_CONSTANT_DECL: "definition", K.CXX_NEW_EXPR: "size", K.DECL_REF_EXPR: "template argument",
                    K.MEMBER_REF_EXPR: "template argument", K.CXX_BASE_SPECIFIER: "template argument"}.get(kind, "expression"), "", ""
        return "expression", "", ""

    def passed(self, call, child) -> tuple[str, str, str]:
        called = call.referenced
        if called is None or called.kind not in scan.FUNCTIONS:
            return "expression", "", ""
        inside, arguments = operands(call)
        number = next((at for at, one in enumerate(arguments) if one == child), None)
        if number is None:
            return "expression", "", ""
        if called.spelling in ("operator<<", "operator>>"):
            return "stream", "", ""
        library, class_ = not mine(called), called.semantic_parent
        template = called.specialized_template is not None or class_ is not None and class_.specialized_template is not None
        if inside is not None and (library and called.spelling in INDEXED or template and called.spelling == "operator[]") and number == 0:
            key = self.array(inside)
            return ("index", key, "") if key else ("expression", "", "")
        if inside is not None and library and called.spelling in ELEMENT:
            key = self.thing(inside)
            return ("store", key, "") if key else ("expression", "", "")
        key = self.parameter(called, number)
        return ("argument", key, "") if key else ("expression", "", "")

    def initialized(self, declared, children: list, index: int, column: str | None) -> tuple[str, str, str]:
        child = children[index]
        if child.extent.start.file and declared.location.file and child.extent.start.file.name == declared.location.file.name \
                and declared.extent.start.offset <= child.extent.start.offset < declared.location.offset:
            return "template argument", "", ""
        key = self.declared(declared)
        if column is not None:
            return "table", key and key + column, ""
        if declared.kind == K.FIELD_DECL and declared.is_bitfield():
            return "bit width", "", ""
        if declared.type.kind in ARRAYS and child.kind != K.STRING_LITERAL:
            before = sum(declared.location.offset < one.extent.start.offset < child.extent.start.offset for one in children
                         if one.kind.is_expression() and one.kind not in (K.INIT_LIST_EXPR, K.STRING_LITERAL))
            return ("length", key + DIMENSION * before + LENGTH, "") if key else ("expression", "", "")
        if self.constant(declared):
            return "definition", "", ""
        return ("argument" if declared.kind == K.PARM_DECL else "store", key, "") if key else ("expression", "", "")

    # the walk ---------------------------------------------------------------------------------------------------------

    def note(self, cursor, frames: list, name: str | None, value: int | None = None, text: str = "") -> None:
        if (place := self.place(cursor)) is None:
            return
        role, key, order = self.meets(frames)
        if role == "null" and name is not None:                                     # NULL
            return
        if name is None and role in ("store", "cast") and self.starts(frames):
            role, key = "loop start", ""
        if role == "limit" and name is None and (value == 0 or value == -1 and order in ("GT", "LE")):
            role, key = "sign test", ""
        row = [name if name is not None else value, text, *place, role, key]
        (self.uses if name is not None else self.numbers).append(row)
        if role == "limit" and key.startswith("L:"):
            guard = next((parent.extent for parent, _, _ in reversed(frames) if parent.kind in GUARDS), None)
            if guard is not None and guard.start.file:
                self.limits.append((row, name is not None, key, order, guard.start.file.name, guard.start.offset, guard.end.offset))

    @staticmethod
    def starts(frames: list) -> bool:
        """The value stands in the first part of the head of a `for`."""
        for at in range(len(frames) - 1, 0, -1):
            if (parent := frames[at - 1][0]).kind == K.FOR_STMT:
                part, first = frames[at][0], frames[at - 1][2] == 0
                return first and (part.kind == K.DECL_STMT or part.kind == K.BINARY_OPERATOR and part.binary_operator.name == "Assign")
            if parent.kind == K.COMPOUND_STMT:
                break
        return False

    def macro(self, cursor, frames: list) -> bool:
        """The whole expression comes from a macro without arguments: it is a use of its name."""
        name, start, *_ = clang.written(cursor.extent.start)
        found = self.expansions.get((name, start))
        if found is None:
            return False
        definition, end = found
        word = WORD.match(self.data.get(name, b""), start)
        last = clang.written(cursor.extent.end)
        if word is None or end != word.end() or last[0] != name or not start <= last[1] <= end:
            return False
        value = clang.evaluated(cursor)
        if isinstance(value, int) and definition is not None:
            self.note(cursor, frames, self.macro_name(definition, value))
        return True

    def number(self, cursor, literal, frames: list) -> None:
        """`cursor` is the literal, or its sign with it."""
        name, start, *_ = clang.written(literal.location)
        if name not in self.files:
            return
        word = NUMBER.match(self.data[name], start)
        if word is None:
            if WORD.match(self.data[name], start) and (name, start) in self.expansions:         # it stands in the macro
                return
            token = next(literal.get_tokens(), None)                                            # clang.kept has moved it in its line
            if token is None or not token.spelling[:1].isdigit():
                return
            text = token.spelling
        else:
            text = word[0].decode()
        value = parsed(text) if cursor is literal else clang.evaluated(cursor)
        if isinstance(value, int):
            self.note(cursor, frames, None, value, text if cursor is literal else clang.unary(cursor) + text)

    def walk(self, cursor, frames: list) -> None:
        kind = cursor.kind
        if kind == K.MACRO_DEFINITION:
            return self.macro_definition(cursor)
        if kind == K.MACRO_INSTANTIATION:
            start, end = cursor.extent.start, cursor.extent.end
            self.expansions[start.file.name, start.offset] = cursor.referenced, end.offset
            return None
        if kind.is_expression() and frames and self.macro(cursor, frames):
            return None
        children = list(cursor.get_children())
        if kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR, K.CALL_EXPR, K.ARRAY_SUBSCRIPT_EXPR) and cursor.type.get_canonical().kind == T.ENUM:
            self.feed(cursor, frames)
        if kind == K.INTEGER_LITERAL:
            return self.number(cursor, cursor, frames)
        if kind == K.UNARY_OPERATOR:
            operator, inner = clang.unary(cursor), scan.strip(children[0])
            if operator in ("-", "~") and inner.kind == K.INTEGER_LITERAL and not self.macro(inner, []):
                return self.number(cursor, inner, frames)
            if operator in ("++", "--", "post++", "post--"):
                self.counted.add(self.thing(children[0]))
        elif kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR):
            named = cursor.referenced
            if named is not None and (named.kind == K.ENUM_CONSTANT_DECL or self.constant(named)):
                self.note(cursor, frames, self.name(named))
        elif kind in BINARY and len(children) == 2:
            self.calculated(cursor.binary_operator.name, *children, frames)
        elif kind == K.ENUM_DECL:
            for child in children:
                if child.kind == K.ENUM_CONSTANT_DECL:
                    self.name(child)
        elif kind == K.VAR_DECL:
            if self.constant(cursor):
                self.name(cursor)
            elif children and children[-1].kind.is_expression() and cursor.type.kind not in ARRAYS:
                if (key := self.declared(cursor)).startswith("L:"):
                    self.flows[key] |= self.sources(children[-1])
        elif kind == K.ARRAY_SUBSCRIPT_EXPR:
            self.subscript(cursor, children[0], children[1])
        elif kind == K.CALL_EXPR and cursor.spelling == "operator[]":
            inside, arguments = operands(cursor)
            if inside is not None and arguments:
                self.subscript(cursor, inside, arguments[0])
        elif kind == K.CONSTRUCTOR:
            for member, value in zip(children, children[1:]):
                if member.kind == K.MEMBER_REF and value.kind.is_expression() and member.referenced:
                    self.gives(self.declared(member.referenced), value)
        elif kind == K.RETURN_STMT and children:
            function = next((parent for parent, _, _ in reversed(frames) if parent.kind in scan.FUNCTIONS), None)
            if function is not None:
                self.results[self.result(function)] |= self.sources(children[0])
        for index, child in enumerate(children):
            frames.append((cursor, children, index))
            self.walk(child, frames)
            frames.pop()
        return None

    def feed(self, cursor, frames: list) -> None:
        """A variable of an enumeration, not one of its values, meets a destination: `armies[side]`."""
        value = cursor.kind == K.DECL_REF_EXPR and cursor.referenced is not None and cursor.referenced.kind == K.ENUM_CONSTANT_DECL
        if frames and not value:
            role, key, _ = self.meets(frames)
            if key and role not in ("cast", "mask", "length"):
                self.fed[key].add(self.enum_name(cursor.type.get_canonical().get_declaration()))

    def calculated(self, operator: str, left, right, frames: list) -> None:
        if operator in STEPS or operator in ("Mul", "Div", "Rem"):
            self.counted |= {self.thing(left), self.thing(right)}
        elif operator in ("Add", "Sub"):
            # `k_row + level` finds a text for a kind; the sum of two variables is one of numbers.
            if not any(isinstance(clang.evaluated(side), int) for side in (left, right)):
                self.counted |= {self.thing(left), self.thing(right)}
        elif operator == "Assign":
            key = self.thing(left)
            if key.startswith("L:"):
                found = self.sources(right)
                self.flows[key] |= found
                if UNKNOWN in found and any(part.kind == K.DECL_REF_EXPR and part.spelling == key.rpartition("@")[2]
                                            for part in right.walk_preorder()):
                    self.counted.add(key)                                           # i = i + 1
            else:
                self.gives(key, right)

    def gives(self, key: str, value) -> None:
        for source in self.sources(value):
            if source.startswith("P:") and "\t" not in source and key.startswith("F:"):
                self.given[source].add(key)

    def subscript(self, cursor, array, index) -> None:
        key = self.thing(index)
        if key.startswith("L:") and (dimension := self.array(array)):
            start = cursor.extent.start
            self.subscripts[key].append((dimension, start.file.name if start.file else "", start.offset))

    # after the walk ---------------------------------------------------------------------------------------------------

    def settle(self) -> None:
        """Bounds of loops over an array, then locals that are a copy of one thing."""
        for row, named, key, order, file, start, end in self.limits:
            found = {dimension for dimension, where, offset in self.subscripts[key] if where == file and start <= offset < end}
            for dimension in sorted(found):
                bound = dimension.removesuffix(DIMENSION) + LENGTH if order in ("LT", "GE") else dimension
                (self.uses if named else self.numbers).append([*row[:-2], "bound", bound])

        def whole(keys: set[str]) -> set[str]:
            return {key.split("\t", 1)[0] for key in keys}

        def copy(key: str) -> str:
            for _ in range(8):
                base, *behind = key.split("\t", 1)
                found = self.flows[base] if base.startswith("L:") and base not in self.counted else set()
                if not behind:
                    found = whole(found)
                if len(found) != 1 or UNKNOWN in found:
                    break
                other, *rows = next(iter(found)).split("\t", 1)
                if self.shown[other][3]:                                        # `version = get<short>(stream)` is a thing of its own
                    break
                key = "\t".join([other, *rows, *behind])
            return key

        for row in (*self.uses, *self.numbers):
            row[-1] = copy(row[-1])
        self.joins = []
        for one, others in (*self.given.items(), *self.results.items()):
            others = {copy(other) if other != UNKNOWN else other for other in whole(others)}
            if len(others) == 1 and UNKNOWN not in others and not (other := next(iter(others))).startswith("L:"):
                self.joins.append([one, other])
        self.counted = {copy(key) for key in self.counted if key}
        fed, self.fed = self.fed, defaultdict(set)
        for key, domains in fed.items():
            self.fed[copy(key)] |= domains


def facts(source: Path, files: list[Path]) -> dict:
    found = Sites(source, scan.dependencies(source), files)
    errors = [f"{Path(d.location.file.name).name if d.location.file else '-'}:{d.location.line}: {d.spelling}"
              for d in found.unit.diagnostics if d.severity >= cindex.Diagnostic.Error]
    keys = [*(row[-1] for row in (*found.uses, *found.numbers)), *(key for pair in found.joins for key in pair)]
    reached = {key.split("\t")[0] for key in keys}
    return {"names": found.names, "shown": {key: row for key, row in found.shown.items() if key in reached},
            "uses": found.uses, "numbers": found.numbers, "joins": found.joins, "counted": sorted(found.counted),
            "fed": {key: sorted(domains) for key, domains in found.fed.items() if key.split("\t")[0] in reached}, "errors": errors}


def owners() -> dict[str, tuple[Path, list[Path]]]:
    """Unit -> its source, and the files that are read with it. The editor compiles files of the game, too."""
    seen, found = set(), {}
    for unit, row in sources().items():
        if row.path.is_relative_to(ROOT / "src") and row.path not in seen:
            found[unit] = row.path, [path for path in scan.dependencies(row.path) if path not in seen]
            seen.update(found[unit][1])
    return found


def read(unit: str, source: Path, files: list[Path]) -> dict:
    texts = scan.dependencies(source)
    names = [" ".join(str(path.relative_to(ROOT)) for path in paths).encode() for paths in (files, texts)]
    key = shared.digest([*scan.programs(__file__), *names, *(text.encode("latin-1") for text in texts.values())])
    return shared.kept("values", unit, key, lambda: facts(source, files))


def every() -> list[dict]:
    clang.mirror()
    shared.folder("values")             # asked once, and not by every process
    rows = [(unit, source, files) for unit, (source, files) in owners().items()]
    with ProcessPoolExecutor(scan.JOBS) as pool:
        return list(pool.map(read, *zip(*rows), chunksize=2))
