"""homm4.core.resources - the resources of an executable, and those of a compiled script (.res).

    .rsrc   type / name / language --> address, size         the order of the addresses is that of the script
    .res    | sizes, type, name, language | bytes | ...      one record behind the other

An icon or a cursor is a group, which lists its pictures, and one resource for each picture. A file .ico or .cur has both in one.
"""
from __future__ import annotations

import hashlib
import re
import struct
from dataclasses import dataclass
from pathlib import Path

from homm4.core.pe import Pe
from homm4.core.project import SPEC

CURSOR, BITMAP, ICON, GROUP_CURSOR, GROUP_ICON, MANIFEST = 1, 2, 3, 12, 14, 24


@dataclass(frozen=True)
class Resource:
    kind: int | str
    name: int | str
    language: int
    data: bytes

    def __str__(self) -> str:
        return f"resource {self.name} of type {self.kind}, language {self.language}"


def of_image(image: Pe) -> list[Resource]:
    """The resources by address. The section is read as far as the file holds it: GOG's is longer than LINK's."""
    section, found = image.section(".rsrc"), []
    tree = image.data[section.raw:section.raw + section.raw_size]

    def text(value: int) -> int | str:
        if not value >> 31:
            return value
        at = value & 0x7FFFFFFF
        return tree[at + 2:at + 2 + 2 * struct.unpack_from("<H", tree, at)[0]].decode("utf-16le")

    def walk(at: int, path: tuple[int | str, ...]) -> None:
        for entry in range(sum(struct.unpack_from("<HH", tree, at + 12))):
            key, to = struct.unpack_from("<II", tree, at + 16 + 8 * entry)
            if to >> 31:
                walk(to & 0x7FFFFFFF, (*path, text(key)))
            else:
                rva, size = struct.unpack_from("<II", tree, to)
                found.append((rva, Resource(*path, key, tree[rva - section.rva:rva - section.rva + size])))

    walk(0, ())
    return [resource for _, resource in sorted(found, key=lambda item: item[0])]


def as_linked(theirs: Pe, ours: Pe) -> bytes | None:
    """The original's section as LINK wrote it, None if ours is not the same one.

    GOG wrote its own, so the executable does not have LINK's any more. But the SHA-256 of the disc copy's is known. Ours has it
    too, once its addresses count from where the original's section starts.

        type / name / language --> | address, size, 0, 0 | --> bytes
                                       ^ all that moves with the section
    """
    section, start = ours.section(".rsrc"), theirs.section(".rsrc").rva
    tree = bytearray(ours.read(section.rva, section.size))

    def move(at: int) -> None:
        for entry in range(sum(struct.unpack_from("<HH", tree, at + 12))):
            to = struct.unpack_from("<I", tree, at + 20 + 8 * entry)[0]
            if to >> 31:
                move(to & 0x7FFFFFFF)
            else:
                struct.pack_into("<I", tree, to, struct.unpack_from("<I", tree, to)[0] - section.rva + start)

    move(0)
    return bytes(tree) if hashlib.sha256(tree).hexdigest() == SPEC["inputs"]["retail"]["resources_sha256"] else None


def of_script(data: bytes) -> list[Resource]:
    """The records of a .res file, without the empty one that marks it."""
    def text(at: int) -> tuple[int | str, int]:
        if data[at:at + 2] == b"\xff\xff":
            return struct.unpack_from("<H", data, at + 2)[0], at + 4
        end = next(end for end in range(at, len(data), 2) if data[end:end + 2] == b"\0\0")
        return data[at:end].decode("utf-16le"), end + 2

    found, at = [], 0
    while at < len(data):
        size, header = struct.unpack_from("<II", data, at)
        kind, behind = text(at + 8)
        name, behind = text(behind)
        language = struct.unpack_from("<H", data, -(-behind // 4) * 4 + 6)[0]
        if kind != 0:
            found.append(Resource(kind, name, language, data[at + header:at + header + size]))
        at = -(-(at + header + size) // 4) * 4
    return found


def picture_file(resources: list[Resource], group: Resource) -> bytes:
    """The .ico or .cur file that the script names for a group."""
    kind = {GROUP_ICON: ICON, GROUP_CURSOR: CURSOR}[group.kind]
    pictures = {resource.name: resource.data for resource in resources if resource.kind == kind}
    count = struct.unpack_from("<4xH", group.data)[0]
    entries, bodies, at = [], [], 6 + 16 * count
    for index in range(count):
        *look, size, name = struct.unpack_from("<8sIH", group.data, 6 + 14 * index)
        body = pictures[name]
        if kind == CURSOR:      # width, height of both masks together; the picture starts with its hot spot
            width, height = struct.unpack_from("<HH", look[0])
            look, body, size = [struct.pack("<BBBB", width, height // 2, 0, 0) + body[:4]], body[4:], size - 4
        entries.append(look[0] + struct.pack("<II", size, at))
        bodies.append(body)
        at += len(body)
    return group.data[:6] + b"".join(entries) + b"".join(bodies)


def bitmap_file(bitmap: Resource) -> bytes:
    """Prepend BITMAPFILEHEADER. The editor uses indexed, uncompressed Windows DIBs."""
    dib = bitmap.data
    header, bits, compression, used = struct.unpack_from("<I10xHI12xI", dib)
    if header != 40 or bits not in (1, 4, 8) or compression:
        raise ValueError(f"{bitmap} is not an indexed RGB bitmap")
    offset = header + 4 * (used or 1 << bits)
    if offset > len(dib):
        raise ValueError(f"{bitmap} has an incomplete palette")
    return struct.pack("<2sIHHI", b"BM", 14 + len(dib), 0, 0, 14 + offset) + dib


#: What a script takes out of a file, by its statement.
FILES = {"ICON": GROUP_ICON, "CURSOR": GROUP_CURSOR, "BITMAP": BITMAP, "TYPELIB": "TYPELIB"}
STATEMENT = re.compile(r'^(\d+) (' + "|".join(FILES) + r') "((?:res\\\\)?[\w.-]+)"$', re.M)


def script_files(script: Path, original: list[Resource]) -> dict[Path, bytes]:
    """The files that a script names, made from the resources of the original. Only the campaign editor has them in a folder `res`."""
    files = {}
    for number, statement, name in STATEMENT.findall(script.read_text("latin-1")):
        found = [item for item in original if (item.kind, item.name) == (FILES[statement], int(number))]
        if len(found) != 1:
            raise SystemExit(f"{script.name} needs one {statement} {number}, and the program has {len(found)}")
        item, = found
        files[Path(name.replace("\\\\", "/"))] = (bitmap_file(item) if statement == "BITMAP" else item.data if statement == "TYPELIB"
                                                  else picture_file(original, item))
    return files
