"""homm4.core.pe - the one reader of PE files. Addresses are RVAs unless a name says otherwise."""
from __future__ import annotations

import struct
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True)
class Section:
    name: str
    rva: int
    size: int           # in memory
    raw: int            # file offset
    raw_size: int

    @property
    def end(self) -> int:
        return self.rva + self.size

    @property
    def stored(self) -> int:
        """How many of its bytes the file holds; the rest is zero when loaded."""
        return min(self.size, self.raw_size)


class Pe:
    def __init__(self, path: Path):
        self.path = Path(path)
        self.data = data = self.path.read_bytes()
        header = struct.unpack_from("<I", data, 0x3C)[0]
        count, self.stamp, optional = struct.unpack_from("<HI8xH", data, header + 6)
        magic = struct.unpack_from("<H", data, header + 24)[0]
        if magic != 0x10B:
            raise ValueError(f"{path}: not a PE32 image (magic {magic:#x})")
        self.entry = struct.unpack_from("<I", data, header + 24 + 16)[0]
        self.base = struct.unpack_from("<I", data, header + 24 + 28)[0]
        self.directories = [struct.unpack_from("<II", data, header + 24 + 96 + 8 * i) for i in range(16)]
        self.sections = []
        for at in range(header + 24 + optional, header + 24 + optional + 40 * count, 40):
            size, rva, raw_size, raw = struct.unpack_from("<4I", data, at + 8)
            name = data[at:at + 8].rstrip(b"\0").decode("latin-1")
            self.sections.append(Section(name, rva, size, raw, raw_size))
        self.text = self.section(".text")
        self.end = max(section.end for section in self.sections)

    def section(self, name: str) -> Section:
        return next(section for section in self.sections if section.name == name)

    def section_at(self, rva: int) -> Section | None:
        return next((s for s in self.sections if s.rva <= rva < s.end), None)

    def read(self, rva: int, size: int) -> bytes:
        """The loaded bytes: zeros behind a section's stored part."""
        section = self.section_at(rva)
        if section is None or rva + size > section.end:
            raise ValueError(f"{self.path.name}: {rva:#x}+{size:#x} is not inside one section")
        stored = max(0, min(size, section.rva + section.stored - rva))
        at = section.raw + rva - section.rva
        return self.data[at:at + stored] + bytes(size - stored)

    def dword(self, rva: int) -> int:
        return struct.unpack("<I", self.read(rva, 4))[0]

    def in_text(self, rva: int) -> bool:
        return self.text.rva <= rva < self.text.end

    def cstring(self, rva: int, limit: int = 4096) -> bytes:
        """The bytes up to and without the next zero."""
        section = self.section_at(rva)
        data = self.read(rva, min(limit, section.end - rva))
        return data.split(b"\0", 1)[0]

    def fixups(self) -> list[int]:
        """The RVA of each absolute 4-byte field, from the base relocations."""
        found, (at, size) = [], self.directories[5]
        end = at + size
        while at < end:
            page, length = struct.unpack("<II", self.read(at, 8))
            for entry in struct.unpack(f"<{(length - 8) // 2}H", self.read(at + 8, length - 8)):
                if entry >> 12 == 3:
                    found.append(page + (entry & 0xFFF))
            at += length
        return found

    def rich(self) -> list[tuple[int, int, int]]:
        """(product, build, objects) of the Rich header: LINK counts its objects by compiler. What it met first comes last."""
        end = self.data.index(b"Rich")
        key = struct.unpack_from("<I", self.data, end + 4)[0]
        words = [word ^ key for word in struct.unpack_from(f"<{end // 4}I", self.data)]
        rows = words[words.index(int.from_bytes(b"DanS", "little")) + 4:]
        return [(kind >> 16, kind & 0xFFFF, count) for kind, count in zip(rows[::2], rows[1::2])]

    def imports(self) -> dict[int, tuple[str, str]]:
        """IAT slot -> (DLL, name or `#ordinal`)."""
        slots, descriptor = {}, self.directories[1][0]
        while (names := self.dword(descriptor)) or self.dword(descriptor + 12):
            dll = self.cstring(self.dword(descriptor + 12)).decode("latin-1")
            slot = self.dword(descriptor + 16)
            names = names or slot
            while entry := self.dword(names):
                name = f"#{entry & 0xFFFF}" if entry >> 31 else self.cstring(entry + 2).decode("latin-1")
                slots[slot] = (dll, name)
                names, slot = names + 4, slot + 4
            descriptor += 20
        return slots

    def loaded_imports(self) -> list[tuple[str, str]]:
        """(DLL, name) as LINK loaded them, which is the order of their hints. An import by its number has none."""
        slots = self.imports()
        return [slots[slot] for slot in sorted(slots, key=self.dword) if not self.dword(slot) >> 31]
