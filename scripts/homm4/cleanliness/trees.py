"""homm4.cleanliness.trees - the bodies of functions as plain trees, for `homm4 inlines`.

    src/game/*.cpp  include/game/*.h  --libclang-->  build/trees/UNIT.json   one tree for each function with a body

A header is read with the first unit that includes it. A node is [kind, attribute, line, child...]. What one may spell in two ways is
one tree: parentheses, conversions and casts are gone, a named constant of an enum is its number, `a > b` is `b < a`, `p->m` is
`(*p).m`, a member without an object belongs to `*this`, `p` and `p != 0` as a condition are both `nz(p)`, `!` stands only before
what is neither a comparison nor `&&` or `||`, a chain of those is one node, `a = a + b` is `a += b`, `i++;` is `++i;`, every body of
an if or a loop is a block, and an assert is nothing. A call begins with its object.
"""
from __future__ import annotations

import ctypes
import hashlib
import json
import re
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from clang import cindex
from clang.cindex import CursorKind as K
from clang.cindex import TypeKind as T

from homm4.cleanliness import scan
from homm4.core import clang, cpp_tokens
from homm4.core.project import ROOT

CACHE = ROOT / "build/trees"
BINARY = {"Mul": "*", "Div": "/", "Rem": "%", "Add": "+", "Sub": "-", "Shl": "<<", "Shr": ">>", "LT": "<", "GT": ">", "LE": "<=",
          "GE": ">=", "EQ": "==", "NE": "!=", "And": "&", "Xor": "^", "Or": "|", "LAnd": "&&", "LOr": "||", "Assign": "=",
          "MulAssign": "*=", "DivAssign": "/=", "RemAssign": "%=", "AddAssign": "+=", "SubAssign": "-=", "ShlAssign": "<<=",
          "ShrAssign": ">>=", "AndAssign": "&=", "XorAssign": "^=", "OrAssign": "|=", "Comma": ",", "PtrMemD": ".*", "PtrMemI": "->*"}
#: The values of clang's CXUnaryOperatorKind.
UNARY = {1: "post++", 2: "post--", 3: "++", 4: "--", 5: "&", 6: "*", 7: "+", 8: "-", 9: "~", 10: "!"}
OPPOSITE = {"==": "!=", "!=": "==", "<": "<=", "<=": "<"}
CASTS = {K.CSTYLE_CAST_EXPR, K.CXX_STATIC_CAST_EXPR, K.CXX_REINTERPRET_CAST_EXPR, K.CXX_CONST_CAST_EXPR, K.CXX_FUNCTIONAL_CAST_EXPR}
SILENT = {K.TYPE_REF, K.TEMPLATE_REF, K.NAMESPACE_REF}
STATEMENTS = {K.IF_STMT: "if", K.WHILE_STMT: "while", K.DO_STMT: "do", K.FOR_STMT: "for", K.SWITCH_STMT: "switch",
              K.CASE_STMT: "case", K.DEFAULT_STMT: "default", K.BREAK_STMT: "break", K.CONTINUE_STMT: "continue",
              K.GOTO_STMT: "goto", K.LABEL_STMT: "label", K.CXX_TRY_STMT: "try", K.CXX_CATCH_STMT: "catch"}
FUNCTIONS = {K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_TEMPLATE, K.CONVERSION_FUNCTION}
RECORDS = {K.CLASS_DECL, K.STRUCT_DECL, K.UNION_DECL, K.CLASS_TEMPLATE, K.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION}
OUTSIDE = {K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL, *RECORDS}
TRUTH = {"==", "!=", "<", "<=", "&&", "||", "!", "nz", "b"}


def same(one: list, other: list) -> bool:
    """Equal but for the lines."""
    return (one[:2] == other[:2] and len(one) == len(other) and all(map(same, one[3:], other[3:])))


def bare(node: list) -> list:
    """`*&x` and `&*x` are x."""
    child = node[3] if len(node) == 4 else None
    return child[3] if child and {node[0], child[0]} == {"*", "&"} and len(child) == 4 else node


def negate(node: list) -> list:
    kind, attribute, line, *children = node
    if kind == "!":
        return children[0]
    if kind in ("==", "!="):
        return [OPPOSITE[kind], attribute, line, *children]
    if kind in ("<", "<="):
        return [OPPOSITE[kind], attribute, line, *reversed(children)]
    if kind in ("&&", "||"):
        return ["||" if kind == "&&" else "&&", attribute, line, *map(negate, children)]
    if kind == "b":
        return ["b", "false" if attribute == "true" else "true", line]
    return ["!", "", line, node]


class Trees:
    """The functions of these files, {name for clang: name to show}, as one source sees them."""

    def __init__(self, source: Path, files: dict[str, str], unsaved: str | None = None):
        self.files, self.names, self.params, self.found = files, {}, {}, []
        self.unit = cindex.Index.create().parse(str(source), clang.arguments(), [(str(source), unsaved)] if unsaved else None)
        self.unary = cindex.conf.lib.clang_getCursorUnaryOperatorKind
        self.unary.argtypes, self.unary.restype = [cindex.Cursor], ctypes.c_int
        self.inlined = cindex.conf.lib.clang_Cursor_isFunctionInlined
        self.inlined.argtypes, self.inlined.restype = [cindex.Cursor], ctypes.c_uint
        self.evaluate = cindex.conf.lib.clang_Cursor_Evaluate
        self.evaluate.argtypes, self.evaluate.restype = [cindex.Cursor], ctypes.c_void_p
        for name, result in (("getKind", ctypes.c_int), ("getAsLongLong", ctypes.c_longlong), ("getAsDouble", ctypes.c_double),
                             ("dispose", None)):
            function = getattr(cindex.conf.lib, f"clang_EvalResult_{name}")
            function.argtypes, function.restype = [ctypes.c_void_p], result
        self.outside(self.unit.cursor)

    def outside(self, cursor) -> None:
        for child in cursor.get_children():
            if child.location.file is None or child.location.file.name not in self.files:
                continue
            if child.kind in FUNCTIONS and child.is_definition():
                self.function(child)
            elif child.kind in OUTSIDE:
                self.outside(child)

    # names ------------------------------------------------------------------------------------------------------------

    def name(self, declaration) -> str:
        key = declaration.hash
        if key not in self.names:
            parts, parent = [declaration.spelling or "-"], declaration.semantic_parent
            while parent is not None and parent.kind in RECORDS | {K.NAMESPACE}:
                parts.append(parent.spelling if not parent.is_anonymous() else "-")
                parent = parent.semantic_parent
            count = declaration.get_num_template_arguments() if declaration.kind in FUNCTIONS else -1
            types = [declaration.get_template_argument_type(at) for at in range(max(count, 0))]
            if types and all(type_.kind != T.INVALID for type_ in types):       # `get<int>` and `get<char>` are two functions
                spelled = ",".join(type_.get_canonical().spelling for type_ in types)
                spelled = re.sub(r"\blong\b(?! long)", "int", spelled).replace("::", ".")
                parts[0] += "{" + spelled + "}"
            self.names[key] = "::".join(reversed(parts))
        return self.names[key]

    def number(self, cursor) -> str:
        lib, result = cindex.conf.lib, self.evaluate(cursor)
        if not result:
            return "?"
        try:
            kind = lib.clang_EvalResult_getKind(result)
            return (str(lib.clang_EvalResult_getAsLongLong(result)) if kind == 1 else
                    repr(lib.clang_EvalResult_getAsDouble(result)) if kind == 2 else "?")
        finally:
            lib.clang_EvalResult_dispose(result)

    # expressions ------------------------------------------------------------------------------------------------------

    @staticmethod
    def children(cursor) -> list:
        """What the source says: a default argument has no place in it."""
        return [child for child in cursor.get_children() if child.kind not in SILENT and child.extent.start.line]

    def object(self, base, line: int) -> list:
        if base is None or scan.strip(base).kind == K.CXX_THIS_EXPR:
            return ["*", "", line, ["this", "", line]]
        tree = self.expression(base)
        return bare(["*", "", line, tree]) if base.type.get_canonical().kind == T.POINTER else tree

    def truth(self, cursor) -> list:
        """An expression where a bool is wanted."""
        tree = self.expression(cursor)
        inner = scan.strip(cursor)
        if tree[0] in TRUTH or inner.type.get_canonical().kind == T.BOOL:
            return tree
        return ["nz", "", tree[2], tree]

    def expression(self, cursor) -> list:
        kind, line = cursor.kind, cursor.extent.start.line
        children = self.children(cursor)
        if kind in scan.THROUGH and len(children) == 1 or kind in CASTS and children:
            return self.expression(children[-1])
        if kind in (K.INTEGER_LITERAL, K.CHARACTER_LITERAL):
            return ["i", self.number(cursor), line]
        if kind == K.FLOATING_LITERAL:
            return ["f", self.number(cursor), line]
        if kind == K.STRING_LITERAL:
            return ["s", cursor.spelling, line]
        if kind == K.CXX_BOOL_LITERAL_EXPR:
            token = next(cursor.get_tokens(), None)
            return ["b", "true" if token is None or token.spelling == "true" else "false", line]
        if kind == K.CXX_THIS_EXPR:
            return ["this", "", line]
        if kind == K.DECL_REF_EXPR:
            return self.reference(cursor, line)
        if kind == K.MEMBER_REF_EXPR:
            member = cursor.referenced
            if member is not None and member.kind == K.VAR_DECL:
                return ["g", self.name(member), line]
            return [".", self.name(member) if member is not None else cursor.spelling, line,
                    self.object(children[0] if children else None, line)]
        if kind == K.CALL_EXPR:
            return self.call(cursor, children, line)
        if kind in (K.BINARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR) and len(children) == 2:
            return self.binary(BINARY.get(cursor.binary_operator.name, "?"), children, line)
        if kind == K.UNARY_OPERATOR and len(children) == 1:
            operator = UNARY.get(self.unary(cursor), "?")
            return negate(self.truth(children[0])) if operator == "!" else bare([operator, "", line, self.expression(children[0])])
        if kind == K.CONDITIONAL_OPERATOR and len(children) == 3:
            return ["?:", "", line, self.truth(children[0]), *map(self.expression, children[1:])]
        if kind == K.CXX_UNARY_EXPR:
            return ["sizeof", self.number(cursor), line]
        if kind == K.CXX_NEW_EXPR:
            return ["new", cursor.type.get_pointee().spelling, line, *map(self.expression, children)]
        names = {K.ARRAY_SUBSCRIPT_EXPR: "[]", K.CXX_DELETE_EXPR: "delete", K.INIT_LIST_EXPR: "init"}
        return [names.get(kind, kind.name), "" if kind in names else cursor.spelling, line, *map(self.expression, children)]

    def binary(self, operator: str, children: list, line: int) -> list:
        if operator in ("&&", "||"):
            sides = map(self.truth, children)
            return [operator, "", line, *(part for side in sides for part in (side[3:] if side[0] == operator else [side]))]
        left, right = map(self.expression, children)
        if operator in (">", ">="):
            return [{">": "<", ">=": "<="}[operator], "", line, right, left]
        if operator in ("==", "!="):
            for one, other in ((left, right), (right, left)):
                if other[:2] == ["i", "0"]:
                    found = one if one[0] in TRUTH else ["nz", "", line, one]
                elif other[0] == "b":
                    found = one if other[1] == "true" else negate(one)
                else:
                    continue
                return found if operator == "!=" and other[0] == "i" or operator == "==" and other[0] == "b" else negate(found)
        if operator == "=" and f"{right[0]}=" in BINARY.values() and right[0] not in ("=", "!", "<") and same(right[3], left):
            return [f"{right[0]}=", "", line, left, *right[4:]]
        return [operator, "", line, left, right]

    def reference(self, cursor, line: int) -> list:
        target = cursor.referenced
        if target is None:
            return ["?", cursor.spelling, line]
        if target.kind == K.ENUM_CONSTANT_DECL:
            return ["i", str(target.enum_value), line]
        if target.kind == K.PARM_DECL:
            place = self.params.get(target.hash)
            return ["l", target.spelling, line] if place is None else ["p", str(place), line]
        if target.kind == K.VAR_DECL and target.semantic_parent.kind in FUNCTIONS and target.storage_class != cindex.StorageClass.STATIC:
            return ["l", target.spelling, line]
        return ["fn" if target.kind in FUNCTIONS else "g", self.name(target), line]

    def call(self, cursor, children: list, line: int) -> list:
        target = cursor.referenced
        if target is None:                                              # what it calls depends on a template
            if not children:
                return ["callp", cursor.spelling, line]
            first = scan.strip(children[0])
            if len(children) == 1 and first.kind not in (K.MEMBER_REF_EXPR, K.DECL_REF_EXPR, K.OVERLOADED_DECL_REF):
                return self.expression(first)                           # a copy
            arguments = map(self.expression, children[1:])
            if first.kind == K.MEMBER_REF_EXPR:
                return ["call", first.spelling, line, self.object(next(iter(self.children(first)), None), line), *arguments]
            if first.kind in (K.DECL_REF_EXPR, K.OVERLOADED_DECL_REF) and first.spelling:
                return ["call", first.spelling, line, *arguments]
            return ["callp", "", line, self.expression(first), *arguments]
        if target.kind == K.CONSTRUCTOR:
            if len(children) == 1 and target.is_copy_constructor():
                return self.expression(children[0])
            return ["ctor", self.name(target.semantic_parent), line, *map(self.expression, children)]
        operands, called = [], False
        for child in children:
            inner = scan.strip(child)
            if not called and inner.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and inner.referenced == target:
                called = True
                if inner.kind == K.MEMBER_REF_EXPR and not target.is_static_method():
                    operands.insert(0, self.object(next(iter(self.children(inner)), None), line))
            elif child.kind.is_expression():
                operands.append(self.expression(child))
        if target.spelling == "operator=" and len(operands) == 2:
            return ["=", "", line, *operands]
        return ["call", self.name(target), line, *operands]

    # statements -------------------------------------------------------------------------------------------------------

    def body(self, cursor) -> list:
        """The statements of a block, or of the one statement that stands without braces."""
        parts = self.children(cursor) if cursor.kind == K.COMPOUND_STMT else [cursor]
        return ["{}", "", cursor.extent.start.line, *(tree for part in parts for tree in self.statement(part))]

    def statement(self, cursor) -> list[list]:
        kind, line = cursor.kind, cursor.extent.start.line
        if kind == K.COMPOUND_STMT:
            return [self.body(cursor)]
        if kind == K.DECL_STMT:
            return [tree for child in self.children(cursor) for tree in self.variable(child)]
        if kind == K.VAR_DECL:
            return self.variable(cursor)
        if kind == K.NULL_STMT:
            return []
        if kind == K.RETURN_STMT:
            return [["return", "", line, *map(self.expression, self.children(cursor))]]
        if kind == K.IF_STMT:
            condition, *blocks = self.children(cursor)
            return [["if", "", line, self.truth(condition), *map(self.body, blocks)]]
        if kind in (K.WHILE_STMT, K.DO_STMT):
            parts = self.children(cursor)
            block, condition = parts if kind == K.DO_STMT else reversed(parts)
            return [[STATEMENTS[kind], "", line, self.truth(condition), self.body(block)]]
        if kind == K.FOR_STMT:
            *head, block = self.children(cursor)
            found = []
            for part in head:
                if part.kind == K.DECL_STMT:
                    found += self.statement(part)
                else:
                    tree = self.step(self.expression(part))
                    found.append(self.truth(part) if tree[0] in ("l", "p", ".", "call") else tree)
            return [["for", "", line, *found, self.body(block)]]
        if kind in STATEMENTS:
            parts = [self.expression(child) if child.kind.is_expression() else self.body(child) for child in self.children(cursor)]
            return [[STATEMENTS[kind], "", line, *parts]]
        tree = self.step(self.expression(cursor))
        return [] if tree[0] == "i" else [tree]             # what an assert leaves

    @staticmethod
    def step(tree: list) -> list:
        return [tree[0].removeprefix("post"), *tree[1:]] if tree[0] in ("post++", "post--") else tree

    def variable(self, cursor) -> list[list]:
        if cursor.kind != K.VAR_DECL:
            return []
        value = [self.expression(child) for child in self.children(cursor) if child.kind.is_expression()][-1:]
        if value and value[0][0] == "ctor" and len(value[0]) == 3:
            value = []
        static = cursor.storage_class == cindex.StorageClass.STATIC
        return [["static" if static else "decl", cursor.spelling, cursor.extent.start.line, *value]]

    def function(self, cursor) -> None:
        parts = list(cursor.get_children())
        block = next((part for part in parts if part.kind == K.COMPOUND_STMT), None)
        if block is None:
            return
        params = [part for part in parts if part.kind == K.PARM_DECL]
        self.params = {param.hash: at for at, param in enumerate(params)}
        members, member = [], None
        for part in parts:
            if part.kind == K.MEMBER_REF:
                member = part.referenced
            elif member is not None and part.kind.is_expression():
                line, value = part.extent.start.line, self.expression(part)
                if value[0] != "ctor" or len(value) > 3:
                    members.append(["=", "", line, [".", self.name(member), line, self.object(None, line)], value])
                member = None
        body, parent = self.body(block), cursor.semantic_parent
        kind = ("template" if cursor.kind == K.FUNCTION_TEMPLATE or parent.kind == K.CLASS_TEMPLATE
                else "member" if parent.kind in RECORDS else "static" if cursor.storage_class == cindex.StorageClass.STATIC or
                parent.is_anonymous() and parent.kind == K.NAMESPACE else "free")
        inside = cursor.lexical_parent is not None and cursor.lexical_parent.kind in RECORDS
        self.found.append({
            "name": self.name(cursor), "file": self.files[cursor.location.file.name], "line": cursor.extent.start.line,
            "end": cursor.extent.end.line, "class": self.name(parent) if parent.kind in RECORDS else "", "kind": kind,
            "special": {K.CONSTRUCTOR: "constructor", K.DESTRUCTOR: "destructor"}.get(cursor.kind, ""),
            "inline": inside or bool(self.inlined(cursor)), "params": [param.spelling for param in params],
            "title": self.name(cursor).removesuffix(cursor.spelling) + cursor.displayname + " const" * cursor.is_const_method(),
            "signature": self.text(cursor.extent.start, block.extent.start), "body": [*body[:3], *members, *body[3:]]})

    def text(self, start, end) -> str:
        """The source between two places, on one line and without comments."""
        source = scan.texts().get(ROOT / self.files[start.file.name], "").encode("latin-1")[start.offset:end.offset].decode("latin-1")
        return " ".join("".join(one.text if one.kind != "space" else " " for one in cpp_tokens.tokens(source)
                                if one.kind != "comment").split())


def key(unit: str) -> str:
    """Everything that the trees of a unit come from."""
    path = scan.units()[unit]
    parts = [Path(file).read_bytes() for file in (__file__, scan.__file__, clang.__file__)]
    parts += ["\n".join(str(file.relative_to(ROOT)) for file in scan.owners()[unit]).encode()]
    parts += [scan.texts()[file].encode("latin-1") for file in (path, *scan.closure(path))]
    return hashlib.sha256(b"\0".join(parts)).hexdigest()


def read(unit: str) -> list[dict]:
    path, now = CACHE / f"{unit}.json", key(unit)
    if path.is_file() and (old := json.loads(path.read_text()))["key"] == now:
        return old["functions"]
    found = Trees(scan.units()[unit], {str(path): str(path.relative_to(ROOT)) for path in scan.owners()[unit]}).found
    CACHE.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps({"key": now, "functions": found}, separators=(",", ":")))
    return found


def every(names: list[str]) -> dict[str, list[dict]]:
    clang.mirror()
    with ProcessPoolExecutor(scan.JOBS) as pool:
        return dict(zip(names, pool.map(read, names, chunksize=4)))
