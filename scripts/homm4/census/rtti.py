"""homm4.census.rtti - what the executable itself says about its classes, with their names.

    virtual table        the dword in front of it is a locator: where in the object this table's pointer stands,
      |                  the type (`.?AVt_army@@`) and the list of all bases with their places
      v
    | locator | &f1 | &f2 | ...

    record of `throw`    the type and its size

A decorated name of a class is written here as in the names of functions, without `.?AV`: `t_army@@`.
"""
from __future__ import annotations

import re
import struct
from collections.abc import Iterator
from functools import cached_property
from typing import NamedTuple

from homm4.core.pe import Pe, Section

NAME = re.compile(rb"\.\?A[UV][\x21-\x7e]+\0")
#: What a type descriptor has in front of its name: the table of type_info, and a pointer for the runtime.
HEAD = 8
#: Bits of a hierarchy: it has more than one base at a level, one of them is virtual.
VIRTUAL = 2


class Table(NamedTuple):
    """A virtual table."""
    class_: str
    offset: int         # of the pointer to it in the object


class Base(NamedTuple):
    class_: str
    inside: int         # how many of the entries behind it are its own bases
    offset: int
    virtual: bool


class Types:
    def __init__(self, image: Pe):
        self.image = image

    def dwords(self, section: Section) -> Iterator[tuple[int, int]]:
        data = self.image.read(section.rva, section.stored & ~3)
        yield from zip(range(section.rva, section.rva + len(data), 4), (value for value, in struct.iter_unpack("<I", data)))

    @cached_property
    def names(self) -> dict[int, str]:
        """Type descriptor -> class."""
        section = self.image.section(".data")
        data = self.image.read(section.rva, section.stored)
        return {section.rva + match.start() - HEAD: match[0][4:-1].decode("latin-1") for match in NAME.finditer(data)}

    @cached_property
    def locators(self) -> dict[int, tuple[Table, int]]:
        """Locator -> what it says of its table, and the hierarchy: signature 0, offset, offset of a base, type, hierarchy."""
        found, base = {}, self.image.base
        words = list(self.dwords(self.image.section(".rdata")))
        for (rva, signature), (_, offset), (_, _), (_, type_), (_, hierarchy) in zip(words, words[1:], words[2:], words[3:], words[4:]):
            if signature == 0 and type_ - base in self.names and self.image.section_at(hierarchy - base):
                found[rva] = Table(self.names[type_ - base], offset), hierarchy - base
        return found

    @cached_property
    def tables(self) -> dict[int, Table]:
        base = self.image.base
        return {rva + 4: self.locators[value - base][0] for rva, value in self.dwords(self.image.section(".rdata"))
                if value - base in self.locators}

    @cached_property
    def bases(self) -> dict[str, list[Base]]:
        """Class -> all of its bases, each in front of its own."""
        found, image = {}, self.image
        for table, hierarchy in self.locators.values():
            if table.class_ not in found:
                _, _, count, array = struct.unpack("<4I", image.read(hierarchy, 16))
                entries = [struct.unpack("<IIii", image.read(image.dword(array - image.base + 4 * i) - image.base, 16))
                           for i in range(1, count)]
                found[table.class_] = [Base(self.names[type_ - image.base], inside, offset, virtual != -1)
                                       for type_, inside, offset, virtual in entries]
        return found

    def direct(self, class_: str) -> list[Base]:
        """The bases that the class itself names, in the order of the source."""
        found, at, all_ = [], 0, self.bases[class_]
        while at < len(all_):
            found.append(all_[at])
            at += 1 + all_[at].inside
        return found

    def thrown(self) -> Iterator[tuple[int, str, int]]:
        """(RVA, class, size) of the records of `throw`: flags, type, places of the base, size, constructor for a copy."""
        base = self.image.base
        for section in (self.image.section(".rdata"), self.image.section(".data")):
            words = list(self.dwords(section))
            for at in range(len(words) - 6):
                flags, type_, place, no_base, _, size, copy = (value for _, value in words[at:at + 7])
                if (flags < 8 and type_ - base in self.names and place < 0x10000 and no_base == 0xFFFFFFFF and size < 0x10000
                        and (copy == 0 or self.image.in_text(copy - base))):
                    yield words[at][0], self.names[type_ - base], size
