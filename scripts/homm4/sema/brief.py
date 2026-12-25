"""homm4.sema.brief - short forms for reading many functions: read, c, find."""
from __future__ import annotations

import argparse
import mmap
import re
import subprocess

from homm4.core import tables, tsv
from homm4.core.project import ROOT
from homm4.sema import listing
from homm4.sema.function import Function, Index, die

#: Ghidra's text of every function of Complete, `//// <rva>` in front of each. It is made in homm4-symbols, beside this checkout.
GHIDRA = ROOT.parent / "homm4-symbols/work/complete-3.0/all.c"
NAME = re.compile(r"\?[^\s,\]]+")
STRING = "std::basic_string<char, std::char_traits<char>, std::allocator<char>>"
STREAM = "std::basic_streambuf<char, std::char_traits<char>>"

#: Inlined code of the library that comes again and again, in the notation of `condensed`.
IDIOMS = (
    # ~string: the count of owners in front of the text
    (r"(?:lea \w+,\[\w+-0x1\]; )?\b([a-d]l)=B\[\w+-0x1\]; (?:test \1,\1|cmp \1,\w+); je \w+\ncmp \1,-0x1; je \w+\ndec \1; "
     r"B\[\w+(?:-0x1)?\]=\1; ((?:\w+=\w+; )?)(jmp \w+)?\n(\w+:; )?(?:dec \w+; )?>\w+; call operator delete\(void \*\)\nadd esp,0x4",
     r"~string \2\3"),
    (r"(?:lea \w+,\[\w+-0x1\]; )?\b([a-d]l)=B\[\w+-0x1\]; (?:test \1,\1|cmp \1,\w+); je \w+\ncmp \1,-0x1; je \w+\ndec \1; "
     r"B\[\w+(?:-0x1)?\]=\1; ", "~string(part) "),
    (r"call string::_Grow\(unsigned int, bool\)\ntest al,al; je (\w+)\n[^\n]*rep movsd[^\n]*(?:\n\1:;)?", "string::_Grow and copy"),
    (r"or ecx,-0x1; (.*?)repne scasb al,Bes:\[edi\]; not ecx; dec ecx;", r"\1ecx=strlen(edi);"),
)


def short(name: str) -> str:
    """A name as undname spells it, without what every name of the library repeats."""
    name = re.sub(r"\b(class|struct|enum) |[`']", "", name).replace("anonymous namespace::", "")
    name = name.replace(STRING, "string").replace(STREAM, "streambuf").replace("(void)", "()")
    before = None
    while before != name:
        before = name
        name = re.sub(r", std::(allocator|less)<[^<>]*(<[^<>]*(<[^<>]*(<[^<>]*>)?[^<>]*>)?[^<>]*>)?[^<>]*>", "", name)
    return name.replace("std::", "")


def undecorated(names: list[str], returns: bool = False) -> dict[str, str]:
    """Decorated name -> name and parameters, if wanted with the type in front, all in one run of llvm-undname."""
    if not names:
        return {}
    done = subprocess.run(["llvm-undname", "--no-access-specifier", "--no-calling-convention", "--no-member-type",
                           *(() if returns else ("--no-return-type", "--no-variable-type"))], capture_output=True, text=True,
                          input="".join(re.sub(r"%[cC]:\\[Ww]ork\\game\\(\w+)\.cpp\d*", r"\1", name) + "\n" for name in names))
    blocks = (block.strip("\n").split("\n") for block in done.stdout.split("\n\n"))
    return {name: block[-1] if len(block) > 1 else name for name, block in zip(names, blocks)}


def spelled(names: list[str]) -> dict[str, str]:
    """Decorated name -> short name."""
    return {name: short(text) for name, text in undecorated(names).items()}


def condensed(function: Function, sites: frozenset[int]) -> str:
    """One line for each stretch without a branch, call or label.

        eax=[esi+0x4]    mov eax, [esi + 0x4]        B[..], W[..]   a byte, a word
        >eax             push eax                    3c:            somebody jumps here
    """
    image = function.index.image
    rows = [(int(match[1], 16), match[2]) for line in listing.lite(function.target).splitlines()
            if (match := re.match(r"\s*([0-9a-f]+): (.*)", line))]
    labels = {match[1] for _, text in rows if (match := re.match(r"j\w+ 0x([0-9a-f]+)$", text))}
    names = spelled(sorted({name for _, text in rows for name in NAME.findall(text)}))
    out, line = [], []

    def end() -> None:
        if line:
            out.append("; ".join(line))
            line.clear()

    for number, (offset, text) in enumerate(rows):
        if f"{offset:x}" in labels:
            end()
            line.append(f"{offset:x}:")
        text = NAME.sub(lambda match: names[match[0]], text)
        after = rows[number + 1][0] if number + 1 < len(rows) else function.size
        for site in range(function.rva + offset, function.rva + after - 3):
            if site in sites and (words := literal(image, image.dword(site) - image.base)):
                text += f" {words}"
        for long, brief in (("dword ptr ", ""), ("qword ptr ", "Q"), ("byte ptr ", "B"), ("word ptr ", "W"), ("offset ", ""),
                            (", ", ","), (" + ", "+"), (" - ", "-")):
            text = text.replace(long, brief)
        text = re.sub(r"^mov (\S+?),(.+)$", r"\1=\2", text)
        text = re.sub(r"^push (.+)$", r">\1", text)
        line.append(re.sub(r"^j(\w+) 0x", r"j\1 ", text))
        if re.match(r"call|j|ret", text) or len(line) > 14:
            end()
    end()
    result = "\n".join(out)
    for pattern, words in IDIOMS:
        result = re.sub(pattern, words, result)
    return result


def literal(image, rva: int) -> str:
    """The text of a string constant, in quotes."""
    section = image.section_at(rva)
    if section is None or section.name not in (".data", ".rdata"):
        return ""
    text = image.cstring(rva)
    return repr(text.decode("latin-1"))[:80] if text and all(32 <= c < 127 or c in b"\t\n\r" for c in text) else ""


def read(args: argparse.Namespace) -> int:
    index, sites = Index(), frozenset(tables.relocs())
    functions = [Function(index, target, False) for target in args.target]
    names = spelled([function.name for function in functions])
    for function in functions:
        print(f"== {function.rva + index.image.base:#x} {function.size:#x} [{function.unit}] {names[function.name]}")
        print(condensed(function, sites))
    return 0


def c(args: argparse.Namespace) -> int:
    if not GHIDRA.is_file():
        die(f"{GHIDRA} is missing: homm4-symbols makes it with Ghidra")
    index = Index()
    with GHIDRA.open("rb") as file, mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_READ) as text:
        for target in args.target:
            rva = index.rva(target)
            mark = b"//// %x\n" % rva
            at = 0 if text[:len(mark)] == mark else text.find(b"\n" + mark) + 1
            print(f"== {rva + index.image.base:#x} {index.title(rva)}")
            if not at and text[:len(mark)] != mark:
                print("   Ghidra has no text of it")
                continue
            end = text.find(b"\n//// ", at + 1)
            body = text[at + len(mark):end if end > 0 else len(text)].decode("latin-1")
            body = re.sub(r"basic_string<char,\s*(?:struct_)?std::char_traits<char>,\s*(?:class_)?std::allocator<char>_?\s*>", "string", body)
            print(re.sub(r"\n\s*\n+", "\n", body).strip())
    return 0


def find(args: argparse.Namespace) -> int:
    """Names of the executable by address, then inline functions, which only the debug build of 2002 kept."""
    wanted = [re.compile(pattern) for pattern in args.pattern]
    index = Index()
    rows = [(f"{rva + index.image.base:#x} {index.functions[rva].size:#6x} {tables.unit_of(rva)}", name)
            for rva, name in sorted(index.names.items()) if rva in index.functions]
    rows += [(f"  inline {int(row['size'], 0):#6x} {row['unit']}", row["name"])
             for row in tsv.read(tables.SYMBOLS / "shapes.tsv") if row["kind"] == "inline"]
    # Undecorating 40,000 names takes a second, so the pattern has to match the decorated name, or `class::name` as a pair.
    rows = [(place, name) for place, name in rows if any(
        pattern.search(name) or pattern.search("::".join(reversed(name.lstrip("?").split("@")[:2]))) for pattern in wanted)]
    names = spelled(sorted({name for _, name in rows[:args.limit]}))
    for place, name in rows[:args.limit]:
        print(f"{place:<44} {names[name] if not args.decorated else name}")
    if len(rows) > args.limit:
        print(f"... {len(rows) - args.limit} more; --limit shows them")
    return 0 if rows else 1
