"""homm4.core.clang - read C++ with libclang, for tools that ask what an expression is.

The verdict on code is Visual C++'s; clang only finds places in the source. It reads the headers of VC6 from
the image's build folder, linked by lower-case names, with patched copies of those that break the rules of C++ in a way
that clang does not allow. No patch changes what a name means.
"""
from __future__ import annotations

import ctypes
import os
import re
import shutil
from functools import cache
from pathlib import Path

from clang import cindex

from homm4.core import image
from homm4.core.project import ROOT, SPEC, directx, fetched_includes, includes, toolchain, toolchain_includes

MIRROR = ROOT / image.path("build/gen/clang-include")
#: Part of the mirror's stamp: raise it when a patch changes.
VERSION = "7"

DEFAULT_TRAITS = ("class _Tr = char_traits<_E> >", "class _Tr >")               # a default given twice


def manipulators(text: str, *names: str) -> str:
    """ios_base has enumerators with the names of functions of std; VC6 finds the enumerator, clang the function."""
    for name in names:
        text = re.sub(rf"(flags\(\) & |== ){name}\b", rf"\1ios_base::{name}", text)
    return text


def declared(text: str, caller: str, *helpers: str) -> str:
    """The signatures of helpers in front of the template that calls them: VC6 looks them up where it is used."""
    before, found, rest = text.partition("// TEMPLATE FUNCTION " + caller)
    names = "|".join(helpers)
    signatures = re.findall(rf"^template<[^\n]+> inline\s+[^(){{}};]+?\b(?:{names})\([^;{{}}]*?\)(?=\s*{{)", rest, re.M)
    start = before.rfind("\n") + 1
    return text[:start] + "".join(line + ";\n" for line in signatures) + text[start:] if found else text


def string_streams(text: str) -> str:
    text = text.replace("\tclass _Tr = char_traits<_E>,\n\tclass _A = allocator<_E> >", "\tclass _Tr,\n\tclass _A >")
    return re.sub(r"(?<=_M = |_W = |_M \| )(in|out)\b( \| out)?",
                  lambda m: f"ios_base::{m[1]}" + (" | ios_base::out" if m[2] else ""), text)


def file_streams(text: str) -> str:
    """The modes of a stream, but not the functions in() and out() of a codecvt."""
    return re.sub(r"(?<![\w:.>])(in|out|failbit|trunc)(?![\w:])", r"ios_base::\1", text.replace(*DEFAULT_TRAITS))


def deque(text: str) -> str:
    """The iterator uses members of a base that depends on the template; without `this->` clang takes the deque's."""
    start = text.index("\tclass iterator : public const_iterator {")
    end = text.index("\n\t\t};", start)
    return text[:start] + re.sub(r"(?<![.>\w])(_Next|_First|_Last|_Map|_Add)\b", r"this->\1", text[start:end]) + text[end:]


def vector(text: str) -> str:
    text = text.replace("\nclass vector<_Bool, _Bool_allocator> {", "\ntemplate<> class vector<_Bool, _Bool_allocator> {")
    return text.replace("\t\tconst_iterator(const iterator& _X)\n\t\t\t: _Off(_X._Off), _Ptr(_X._Ptr) {}\n", "")


def message_maps(text: str) -> str:
    """Supply the class in &OnSize, which VC6 takes from the scope of _messageEntries."""
    declare = "static const AFX_MSGMAP_ENTRY _messageEntries[];"
    begin = "#define BEGIN_MESSAGE_MAP(theClass, baseClass)"
    return text.replace(declare, "struct _MessageMapOwner; " + declare).replace(
        begin, begin + " struct theClass::_MessageMapOwner { typedef theClass type; };")


def descriptions(text: str) -> str:
    """VC6 looks up ::get_description when it instantiates the script subtype templates. Give clang the base overloads
    of editor_script_action_subtypes.h, editor_script_simple_boolean_expression.h and editor_script_expression_values.h
    as soon as the return type is known."""
    return text + """
class t_editor_script_action;
class t_edit_script_context_info;
class t_editor_script_boolean_expression;
class t_editor_script_numeric_expression;
std::string get_description(t_editor_script_action const&, t_edit_script_context_info const&, int);
std::string get_description(t_editor_script_boolean_expression const&);
std::string get_description(t_editor_script_numeric_expression const&);
"""


def typed_lists(text: str) -> str:
    """Two lists of lists for given types still name the parameters of the template that they stand for."""
    def given(match: re.Match) -> str:
        return re.sub(r"\bBASE_CLASS\b", match[1], re.sub(r"\bTYPE\b", match[2], match[0]))
    return re.sub(r"\bclass CTypedPtrList<(\w+), (\w+ ?\*)>.*?\n};", given, text, flags=re.S)


PATCHES = {
    "algorithm": lambda text: declared(text, "for_each", r"_[A-Z]\w*", "merge"),
    "xutility": lambda text: declared(text, "equal", "mismatch"),
    "utility": lambda text: text.replace(*DEFAULT_TRAITS),
    "streambuf": lambda text: text.replace(*DEFAULT_TRAITS),
    "ios": lambda text: text.replace(*DEFAULT_TRAITS),
    "ostream": lambda text: manipulators(text.replace(*DEFAULT_TRAITS), "unitbuf", "oct", "hex", "dec"),
    "istream": lambda text: manipulators(text.replace(*DEFAULT_TRAITS), "skipws", "oct", "hex", "dec"),
    "xlocale": lambda text: re.sub(r"^class _CRTIMP (codecvt<wchar_t, char, mbstate_t>|ctype<char>)",
                                   r"template<> class _CRTIMP \1", text, flags=re.M),
    "limits": lambda text: re.sub(r"^class _CRTIMP numeric_limits<", "template<> class _CRTIMP numeric_limits<", text,
                                  flags=re.M),
    "functional": lambda text: re.sub(r"(?<!typename )\b_Bfn::(first_argument_type|second_argument_type|result_type)\b",
                                      r"typename _Bfn::\1", text),
    "iterator": lambda text: text.replace("(_X, _C::iterator(_I))", "(_X, typename _C::iterator(_I))"),
    "sstream": string_streams, "fstream": file_streams, "deque": deque, "vector": vector,
    "afxwin.h": message_maps, "afxtempl.h": typed_lists,
    "afxmsg_.h": lambda text: re.sub(r"&(?=memberFxn\b|On\w+)", "&_MessageMapOwner::type::", text),
    "afxwin1.inl": lambda text: re.sub(r" CMenu::operator(?=[=!]=)", " BOOL CMenu::operator", text),
    "afxcom_.h": lambda text: text.replace("::_CIP<_Interface, _IID>()", "::_CIP()"),
    "ocidl.h": lambda text: text.replace("typedef __RPC_FAR *LPFONTEVENTS;", "typedef int __RPC_FAR *LPFONTEVENTS;"),
    # The C runtime takes void*. VC6 lets both string literals through without a cast.
    "assert.h": lambda text: text.replace("_assert(#exp, __FILE__,", "_assert((void*)#exp, (void*)__FILE__,"),
}
if not image.IS_GAME:
    PATCHES.update({
        "string": descriptions,
        # remove_drop_pos returns the pointer, and the brush passes a temporary to map::swap.
        "memory": lambda text: text.replace("explicit auto_ptr(_Ty *", "auto_ptr(_Ty *"),
        "map": lambda text: text.replace("void swap(_Myt& _X)", "void swap(_Myt _X)"),
    })


def bought(text: str) -> str:
    """A header of a bought library. They name each other in any case and with backslashes, and the mirror has lower-case names. VC6
    also takes a function or a member without a type, which is int, a class declared by its full name, `friend class` with a typedef
    and `using` for operators that no class of the library has."""
    text = re.sub(r"^[ \t]*#[ \t]*include\b[^\n]*", lambda match: match[0].replace("\\", "/").lower(), text, flags=re.M)
    text = re.sub(r"^class stingray::foundation::(\w+);", r"namespace stingray { namespace foundation { class \1; } }", text, flags=re.M)
    text = re.sub(r"^((?:inline|[ \t]+virtual|[ \t]+static)[ \t]+)(?=(?:\w+::)?\w+(?:\(\) const)?(?:;|\s*$))", r"\1int ", text, flags=re.M)
    return text.replace("friend class _thisClass;", "friend _thisClass;").replace("using stingray::foundation::operator>>;", "")


@cache
def mirror() -> Path:
    compiler = SPEC["toolchain"]["default"]
    vc = toolchain(compiler)
    fetched = list(fetched_includes().values())
    folders = [directx() / "include", vc / "include", *(vc / path for path in toolchain_includes(compiler)), *fetched]
    stamp, wanted = MIRROR / ".stamp", "\n".join([*map(str, folders), image.pin().get("headers", {}).get("sha256", ""), VERSION, ""])
    if stamp.is_file() and stamp.read_text() == wanted:
        return MIRROR
    fresh = MIRROR.with_name(f".{MIRROR.name}.{os.getpid()}")
    for folder, file in [(folder, file) for folder in folders for file in folder.rglob("*")]:
        target = fresh / file.relative_to(folder).as_posix().lower()
        if file.is_file() and not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            if patch := PATCHES.get(target.relative_to(fresh).as_posix()) or (bought if folder in fetched else None):
                target.write_text(patch(file.read_text("latin-1").replace("\r\n", "\n")), "latin-1")
            else:
                target.symlink_to(file)
    (fresh / stamp.name).write_text(wanted)
    shutil.rmtree(MIRROR, ignore_errors=True)
    fresh.rename(MIRROR)
    return MIRROR


def arguments(warnings: tuple[str, ...] = ()) -> list[str]:
    """What makes clang read a source as VC6 does with the flags of the game, silent but for these warnings."""
    return ["-x", "c++", "-std=c++98", "--target=i686-pc-windows-msvc", "-fms-extensions", "-fms-compatibility",
            "-fms-compatibility-version=12.00", "-fno-delayed-template-parsing", "-ferror-limit=0", "-DNDEBUG", "-D_MT",
            *(("-Wno-everything", *(f"-W{name}" for name in warnings)) if warnings else ("-w",)),
            # Members named `and` and `not`, wchar_t as a typedef, `&get_position()`, and a base whose own name is private.
            "-fno-operator-names", "-Xclang", "-fno-wchar", "-Wno-address-of-temporary", "-Wno-non-pod-varargs", "-fno-access-control",
            *(part for path in includes() for part in ("-I", str(path))), "-isystem", str(mirror())]


#: `new t_text_window(get_font(16), ...)`: VC6 gives the result of a call to a reference that is not const. clang refuses, and the
#: whole statement is gone from its tree. It reads the parameter by value instead.
LENT = re.compile(r"(\bt_cached_ptr<[\w ]+>|\bt_screen_point(?=& point, t_window\* parent, (?:int|t_\w+) \w+)|(?<=swap\()t_vector_set)"
                  r"&(?= \w+[,)])")
EDITOR_LENT = re.compile(r"(t_(?:hero_name|triggerable_event_name|object_script_variable)_enumerator<t_client>|(?<=swap\()t_owned_ptr)"
                         r"&(?= \w+)")

#: The template in clip_list.h uses a class that its users read later. VC6 looks at the body when it is used, clang at once. It reads
#: the header of the class in place of the comment and the declaration.
LATER = re.compile(r"// Keeps the nodes [^\n]+\nclass t_(rect_list_cache);")

#: `::read(stream, data)` in a template: VC6 looks for the function when the template is used. clang does so without the `::`.
GLOBAL = re.compile(r"(?<=\()(!?)::(?=read\(stream, (?:data|\*result)\))")

#: Functions without a result type, which the original has too: `int` stands in the line above.
UNTYPED = re.compile(r"(?:// [^\n]*returns int\.|VA\(0x\w+, 0x\w+\))(?=\n\t?(?:\w+::)?init_dialog\()")


def for_clang(text: str) -> str:
    """The text with what clang reads in another way than VC6, at the same length and with the same lines."""
    def include(match: re.Match) -> str:
        line = f'\n#include "{match[1]}.h"'
        return line.rjust(len(match[0]))

    text = UNTYPED.sub(lambda match: "int".ljust(len(match[0])), LATER.sub(include, text))
    if not image.IS_GAME:
        text = EDITOR_LENT.sub(r"\1 ", text)
        # VC6 chains CString::operator LPCTSTR and the string constructor in the properties page.
        # Direct initialization leaves both names at their offsets if the semicolon takes the next tab.
        text = text.replace("std::string  name = m_name;\n\t", "std::string  name ( m_name)\n;")
        # In DrawItem VC6 accepts 0 beside the LONG of a CSize. Clang needs the two template arguments to agree.
        text = text.replace("maximum(0, (height - size.cy)", "maximum(0L,(height - size.cy)")
    return LENT.sub(r"\1 ", GLOBAL.sub(r"\1  ", text))


def kept(text: str, wanted: set[tuple[str, int]]) -> str:
    """The text with the variables of loops that are used behind them, (name, line), in front of the loop, at the same length:

        for (int i = 0; i < n; i++)     ->     int i = 0;for(; i < n; i++)
    """
    lines = [0, *(match.end() for match in re.finditer("\n", text))]
    loops = set()
    for name, line in wanted:
        head = re.compile(rf"\bfor \(((?:[\w:]+(?:<[^;()]*>)?(?:::\w+)*[&*\s]+)+{re.escape(name)}\b[^;]*;)")
        for loop in reversed(list(head.finditer(text, 0, lines[line - 1]))):
            before = re.sub(r"[ \t]*//[^\n]*", "", text[:loop.start()][-2000:]).rstrip()
            if before.endswith((";", "{", "}")):                                    # not the only statement of an `if`
                loops.add((loop.start(), loop.end(), f"{loop[1]}for(;"))
            break
    for start, end, new in loops:
        text = text[:start] + new + text[end:]
    return text


def surroundings(*local: Path) -> list[bytes]:
    """The compiler, search order and headers outside the per-source dependency walk."""
    folders = includes()
    separate = {ROOT / "include/game", *local}
    headers = sorted({file for folder in folders if folder not in separate for file in folder.glob("*.h")})
    compiler = SPEC["toolchain"]["default"]
    names = [os.environ.get("LIBCLANG_PATH", ""), str(toolchain(compiler)), str(directx()), *toolchain_includes(compiler),
             *(str(folder.relative_to(ROOT)) for folder in folders)]
    return [Path(__file__).read_bytes(), "\n".join(names).encode(),
            *(part for file in headers for part in (str(file.relative_to(ROOT)).encode(), file.read_bytes()))]


def parse(source: Path, texts: dict[Path, str], warnings: tuple[str, ...] = (), *, assertions: bool = False,
          macros: bool = False) -> cindex.TranslationUnit:
    """The tree of a source. `texts` are the files of the game that it can reach, or one that is not on the disk. With `macros` the
    definitions and the uses of all macros stand in front of it."""
    changed = {path: new for path, text in texts.items() if (new := for_clang(text)) != text or path == source}

    def read() -> cindex.TranslationUnit:
        flags = arguments(warnings)
        if assertions:
            flags.remove("-DNDEBUG")
        return cindex.Index.create().parse(str(source), flags,
                                           [(str(path), text.encode("latin-1")) for path, text in changed.items()],
                                           cindex.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD if macros else 0)

    unit = read()
    # VC6 keeps the variable of a loop until the end of the block. clang does not, and drops every statement that uses it later.
    later = {(match[1], found.location.line) for found in unit.diagnostics if found.location.file
             and found.location.file.name == str(source) and (match := re.match(r"use of undeclared identifier '(\w+)'", found.spelling))}
    if later and (text := kept(changed[source], later)) != changed[source]:
        changed[source] = text
        unit = read()
    return unit


def written(location: cindex.SourceLocation) -> tuple[str, int, int, int]:
    """(file, offset in bytes, line, column) of a token as somebody wrote it. That of a macro's argument is its own and not the start of
    the macro; what the macro supplies stands where the macro is used."""
    file, line, column, offset = cindex.c_object_p(), ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
    cindex.conf.lib.clang_getFileLocation(location, ctypes.byref(file), ctypes.byref(line), ctypes.byref(column), ctypes.byref(offset))
    return cindex.File(file).name if file else "", offset.value, line.value, column.value


#: The values of clang's CXUnaryOperatorKind.
UNARY = {1: "post++", 2: "post--", 3: "++", 4: "--", 5: "&", 6: "*", 7: "+", 8: "-", 9: "~", 10: "!"}


def unary(cursor: cindex.Cursor) -> str:
    """The operator of a UNARY_OPERATOR."""
    ask = cindex.conf.lib.clang_getCursorUnaryOperatorKind
    ask.argtypes, ask.restype = [cindex.Cursor], ctypes.c_int
    return UNARY.get(ask(cursor), "?")


@cache
def evaluator():
    """The functions of clang that calculate an expression."""
    lib = cindex.conf.lib
    lib.clang_Cursor_Evaluate.argtypes, lib.clang_Cursor_Evaluate.restype = [cindex.Cursor], ctypes.c_void_p
    for name, result in (("getKind", ctypes.c_int), ("getAsLongLong", ctypes.c_longlong), ("getAsDouble", ctypes.c_double),
                         ("dispose", None)):
        function = getattr(lib, f"clang_EvalResult_{name}")
        function.argtypes, function.restype = [ctypes.c_void_p], result
    return lib


def evaluated(cursor: cindex.Cursor) -> int | float | None:
    """The number that an expression or a constant is, if clang can tell."""
    lib = evaluator()
    if not (result := lib.clang_Cursor_Evaluate(cursor)):
        return None
    try:
        kind = lib.clang_EvalResult_getKind(result)
        return (lib.clang_EvalResult_getAsLongLong(result) if kind == 1 else
                lib.clang_EvalResult_getAsDouble(result) if kind == 2 else None)
    finally:
        lib.clang_EvalResult_dispose(result)
