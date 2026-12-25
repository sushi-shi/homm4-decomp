"""homm4.core.decorated - classes in the decorated names of VC6.

    ??0t_impl@t_town_window@@QAE@XZ                     t_impl@t_town_window@@          t_town_window::t_impl
    ?size@?$vector@Vt_army@@V?$allocator@...@@QBEIXZ    the vector and its first argument, t_army@@
    t_key@?%C:\\work\\game\\army.cpp12800252@@            -::t_key of army.cpp, in a namespace without a name

`llvm-undname` gives the whole name in words. This gives the piece of the name itself, as type information has it, too.
"""
from __future__ import annotations

import re
from typing import NamedTuple

NAMELESS = re.compile(r"\?%.*?([^\\/@]+)\.(?:cpp|c)\d+@$", re.I)
POINTERS = "PQAB"
CLASSES = "VUT"


class Class(NamedTuple):
    text: str               # as decorated, with the last @
    name: str               # `outer::inner`; `-` for a namespace without a name
    source: str             # the source file of that namespace, or `-`
    template: bool          # an instance of a class template, or something inside of one


class Unread(ValueError):
    """A form that no class of the game needs: an address as argument, a class in a function."""


def end(text: str, at: int) -> int:
    """Behind a qualified name that begins at `at`."""
    while text[at] != "@":
        if text.startswith("?$", at):
            at = text.index("@", at) + 1
            while text[at] != "@":
                at = argument(text, at)
            at += 1
        elif text[at].isdigit():
            at += 1
        elif text[at] == "?" and text[at + 1] not in "%A":
            raise Unread(text)
        else:
            at = text.index("@", at) + 1
    return at + 1


def argument(text: str, at: int) -> int:
    """Behind an argument of a template."""
    if text.startswith("$0", at):
        at += 2 + (text[at + 2] == "?")
        return at + 1 if text[at].isdigit() else text.index("@", at) + 1
    if text[at] == "$":
        raise Unread(text)
    if text[at] in POINTERS:
        if text[at + 1] == "6":
            raise Unread(text)
        return argument(text, at + 2)
    if text[at] in CLASSES:
        return end(text, at + 1)
    if text[at] == "W":
        return end(text, at + 2)
    return at + 1 + (text[at] == "_")


def class_at(text: str, at: int = 0, before: tuple[str, ...] = ()) -> Class:
    """The class whose name begins at `at`. `before` are the names in front of it: a digit means the n-th name once more."""
    try:
        stop = end(text, at)
    except (IndexError, ValueError):            # also a name that VC6 has cut off
        raise Unread(text) from None
    known, parts, source, template, first = [*before], [], "-", False, at
    while text[at] != "@":
        if text.startswith("?$", at):
            start = at
            at = text.index("@", at) + 1
            while text[at] != "@":
                at = argument(text, at)
            at += 1
            parts.append(text[start:at])
            template = True
        elif text[at].isdigit():
            if int(text[at]) >= len(known):
                raise Unread(text)
            parts.append(known[int(text[at])])
            at += 1
            continue
        else:
            start, at = at, text.index("@", at) + 1
            if text[start] == "?":
                match = NAMELESS.match(text[start:at])
                source = f"{match[1].lower()}.cpp" if match else "?"
                parts.append("-")
            else:
                parts.append(text[start:at - 1])
        known.append(parts[-1])
    return Class(text[first:stop], "::".join(reversed(parts)), source, template)


def member_of(name: str) -> tuple[Class, str] | None:
    """The class of a constructor, a destructor or another member function, and what stands in front of it."""
    if not (match := re.match(r"\?(\?_[A-Z]|\?[0-9A-Z]|[A-Za-z_]\w*@)", name)):
        return None
    try:
        class_ = class_at(name, match.end(), () if match[1].startswith("?") else (match[1],))
    except Unread:
        return None
    # `Y` begins the type of a function that belongs to no class, and a digit that of a variable.
    return (class_, match[1]) if name[match.end() + len(class_.text):][:1] not in ("Y", "", *"0123456789") else None


def element(class_: Class) -> Class | None:
    """The first argument of a class template, if it is a class."""
    match = re.match(r"\?\$\w+@", class_.text)
    try:
        return class_at(class_.text, match.end() + 1) if match and class_.text[match.end()] in CLASSES else None
    except Unread:
        return None
