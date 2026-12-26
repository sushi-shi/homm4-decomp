"""homm4.core.undname - decorated names in words, in a short form for reading."""
from __future__ import annotations

import re
import subprocess

STRING = "std::basic_string<char, std::char_traits<char>, std::allocator<char>>"
STREAM = "std::basic_streambuf<char, std::char_traits<char>>"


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
