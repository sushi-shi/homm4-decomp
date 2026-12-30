"""Use the two Stingray libraries from the user's copy of the campaign editor.

The game does not use either. The editor uses MFC from the SDK and the
Objective Toolkit and Foundation from its own pinned program. Only the ranges
in toolkit-sections.tsv are link inputs. Keep these out of the sources, the
function comparisons and the repository.

Each range becomes a relocatable section. Local transfers within a section
already have the right displacement. Crossings need symbols, as do the
addresses of code, data and imports. Resolve references out of the libraries
against the editor's objects, the SDK and the import libraries. The local
archives group sections by library. No original library member boundaries
are assumed.

What a member needs decides which objects of MFC and of the runtime LINK loads
behind the Toolkit, and where. It looks for the names in their order in the
member, so they stand here as Visual C++ would have written them (mentions).
Functions that LINK dropped named more than the program shows. Their names
are in toolkit-requests.tsv, each with what proves it.
"""
from __future__ import annotations

import hashlib
import struct
from bisect import bisect_right
from collections import defaultdict
from collections.abc import Iterator
from dataclasses import dataclass, replace
from itertools import accumulate
from pathlib import Path

import capstone

from homm4 import model
from homm4.census import libraries, library_objects, loading, rtti
from homm4.compile import cc
from homm4.core import coff, image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.project import ROOT, find_ci, sources, toolchain
from homm4.delink import targets


REQUESTS = tables.RETAIL / "toolkit-requests.tsv"
#: The compiler of the Toolkit by its number in the Rich header, C++ of Service Pack 3, and how many of its objects LINK met.
COMPILER = 11, 8447
OBJECTS = 48


@dataclass(frozen=True)
class Part:
    library: str
    name: str
    start: int
    end: int
    alignment: int
    once: str = ""              # the library function that has these bytes, too: LINK chooses one of the two

    def __contains__(self, address: int) -> bool:
        return self.start <= address < self.end

    def section(self, program: Pe) -> coff.Section:
        size = self.end - self.start
        if self.name.startswith(".text"):
            flags = 0x60000020
        elif self.name == ".bss":
            flags = 0xC0000080
        elif self.name in (".data", ".CRT$XCU"):
            flags = 0xC0000040
        else:
            flags = 0x40000040
        if self.once:
            flags |= coff.COMDAT
        data = b"" if self.name == ".bss" else program.read(self.start, size)
        return coff.Section(self.name, flags | (self.alignment.bit_length() << 20), data, size)


def parts() -> list[Part]:
    spans = []
    for row in tsv.read(tables.RETAIL / "toolkit-sections.tsv"):
        span = Part(row["library"], row["section"], int(row["start"], 16), int(row["end"], 16), int(row["alignment"]))
        if (span.start >= span.end or span.library not in ("toolkit", "foundation") or span.alignment not in (1, 4, 8, 16)
                or span.start % span.alignment or any(p.start < span.end and span.start < p.end for p in spans)):
            raise SystemExit(f"[link] invalid or overlapping Stingray contribution at {span.start:#x}")
        spans.append(span)
    return spans


def apart(spans: list[Part], program: Pe) -> list[Part]:
    """`spans` with what LINK chose between the Toolkit's and a library's in sections of their own."""
    for row in tsv.read(REQUESTS):
        if row["kind"] in ("inline", "type", "equal"):
            at, name = int(row["at"], 16), row["name"]
            index = next(index for index, part in enumerate(spans) if at in part)
            whole, stop = spans[index], at + int.from_bytes(twin(name)[:4], "little")
            behind = stop + -stop % whole.alignment
            if any(program.read(stop, behind - stop)):
                raise SystemExit(f"[link] {name} does not end at {stop:#x}")
            pieces = [replace(whole, end=at), replace(whole, start=at, end=stop, once=name), replace(whole, start=behind)]
            spans[index:index + 1] = [piece for piece in pieces if piece.start < piece.end]
    return spans


def twin(name: str) -> bytes:
    """What the library's object says of the section of this name: its length, relocations, checksum, and how LINK chooses."""
    for compiler, relative in libraries.archives():
        for member, data in coff.members(toolchain(compiler) / relative):
            if name.encode("latin-1") in data:
                object_ = coff.Coff.parse(data, member)
                for symbol in object_.symbols:
                    if symbol.name == name and symbol.section > 0 and object_.sections[symbol.section - 1].once:
                        return next(s.aux for s in object_.symbols if s.section == symbol.section and s.storage == coff.STATIC and s.aux)
    raise SystemExit(f"[link] no library has {name} in a section of its own")


def original() -> Pe:
    pin = image.pin()
    path = ROOT / pin["path"]
    if image.KEY != "editor" or not path.is_file():
        raise SystemExit("[link] supply the original campaign editor with homm4 --image editor init --exe PATH")
    if path.stat().st_size != pin["size"] or hashlib.sha256(path.read_bytes()).hexdigest() != pin["sha256"]:
        raise SystemExit(f"[link] {path} is not the pinned campaign editor")
    return Pe(path)


def transfers(program: Pe, code: list[tuple[int, int]]) -> Iterator[tuple[int, int, int]]:
    """REL32 calls and branches. The end of the instructions precedes any switch table."""
    dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for start, size in code:
        for at, length, mnemonic, operand in dis.disasm_lite(program.read(start, size), start):
            if (length == 5 and mnemonic in ("call", "jmp") or length == 6 and mnemonic.startswith("j")) and operand.startswith("0x"):
                yield at + length - 4, int(operand, 16), coff.REL32


def fields(program: Pe, spans: list[Part]) -> Iterator[tuple[int, int, int]]:
    """Site, destination and COFF relocation kind for each field of the two libraries."""
    def owns(rva: int) -> bool:
        return any(rva in part for part in spans)

    low, high = program.text.rva, program.section(".data").end
    code = [(f.rva, f.code) for f in tables.functions() if owns(f.rva)]
    handlers = [(int(row["rva"], 16), int(row["size"], 16)) for row in tsv.read(targets.FUNCLETS) if owns(int(row["owner"], 16))]
    absolute = {site for site in tables.relocs() if owns(site)}
    # The census leaves the exception funclets to a separate pass. They have no switch tables.
    dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for at, size in handlers:
        if not owns(at) or not owns(at + size - 1):
            raise SystemExit(f"[link] exception handler outside the Stingray ranges at {at:#x}")
        for ins in dis.disasm(program.read(at, size), at):
            if ins.size >= 5 and ins.bytes[0] not in (0xE8, 0xE9):
                site = ins.address + ins.size - 4
                if low <= program.dword(site) - program.base < high:
                    absolute.add(site)
    for site in sorted(absolute):
        yield site, program.dword(site) - program.base, coff.DIR32
    yield from transfers(program, code + handlers)

    for part in spans:
        if part.name.startswith(".text") or part.name == ".bss":
            continue
        for site in range(part.start, part.end - 3, 4):
            value = program.dword(site)
            if not low <= value - program.base < high:
                continue
            # A colour in the standard colour table, and the final word of a padded string.
            # Even "SECWorkbook" and "SECControlBarInfoEx" end in plausible local addresses.
            if site == 0x35C3F8 and value == 0x808080:
                continue
            if part.name in (".rdata", ".data") and site > part.start and all(32 <= c < 127 for c in program.read(site - 4, 7)):
                continue
            yield site, value - program.base, coff.DIR32


def imports(program: Pe) -> dict[int, str]:
    """The SDK supplies the stdcall suffix. An ordinal import needs its name from names.tsv."""
    entries = program.imports()
    symbols = {}
    folder = toolchain("msvc6-sp5") / "lib"
    for dll in {dll for dll, _ in entries.values()}:
        path = dll.partition(".")[0] + ".lib"
        if not (folder / path.upper()).is_file():
            continue
        for name in coff.public_names(find_ci(folder, path)):
            if name.startswith("__imp__"):
                symbols[dll, name[7:].partition("@")[0]] = name
    return {rva: symbols[key] for rva, key in entries.items() if key in symbols}


def callers() -> tuple[set[str], set[str]]:
    """Public symbols of the compiled editor and the names it still needs."""
    defined, used = set(), set()
    for unit in sources():
        obj = coff.Coff.read(cc.BASE / (unit + ".obj"))
        for symbol in obj.symbols:
            if symbol.storage == coff.EXTERNAL:
                if symbol.section > 0 or symbol.common:
                    defined.add(symbol.name)
                elif symbol.section == 0:
                    used.add(symbol.name)
    return defined, used - defined


def sdk(program: Pe, spans: list[Part]) -> tuple[set[str], dict[bytes, str], dict[int, set[str]]]:
    """The editor only names the SDK routines it uses itself. Recover the other names
    and constants from the matching library sections and their own relocations.
    """
    sdk_names, constants, locations = set(), {}, defaultdict(set)
    zones = [(a, b) for lib, a, b in library_objects.zones(program.text.end) if lib == "nafxcw"]
    placed = [p for p in loading.placed(program, zones[0][0], zones[-1][1]) if not any(p.at in part for part in spans)]
    for p in placed:
        for offset, _, name in p.section.parts:
            locations[p.at + offset].add(name)
    for name, addresses in library_objects.targets(program, placed).items():
        for at in addresses:
            locations[at].add(name)
    for compiler, relative in libraries.archives():
        for member, data in coff.members(toolchain(compiler) / relative):
            obj = coff.Coff.parse(data, member)
            for s in obj.symbols:
                if s.storage != coff.EXTERNAL or (s.section <= 0 and not s.common):
                    continue
                sdk_names.add(s.name)
                if s.section > 0 and s.value == 0 and s.name.startswith("??_C@"):
                    section = obj.sections[s.section - 1]
                    if not section.relocations:
                        constants[section.data] = s.name
    return sdk_names, constants, locations


def descriptor(program: Pe, types: rtti.Types, at: int) -> str:
    """A virtual table or type record identifies its class even where the SDK's code matches several."""
    if at in types.tables:
        return "??_7" + types.tables[at].class_ + "6B@"
    if at in types.names or program.read(at + 8, 4) == b".PAV":
        return "??_R0" + program.cstring(at + 8)[1:].decode("latin-1") + "@8"
    head = program.dword(at) - program.base
    if head in types.names:
        return "??_R1A@?0A@A@" + types.names[head] + "8"
    if program.dword(at + 8) == 0xFFFF and program.section_at(head):
        name = program.cstring(head).decode("latin-1")
        return f"?class{name}@{name}@@2UCRuntimeClass@@B"
    return ""


def mentions(program: Pe, spans: list[Part], fixups: list[tuple[int, int, int]]) -> Iterator[tuple[int, int, int]]:
    """(site, destination, function) in the order in which the compiler listed what its objects need.

    Visual C++ writes the functions as they are defined, and behind each one the names that it is the first to use: the functions
    of the virtual tables that it names, from the last slot to the first, then its own references, from the last to the first.
    The names in a class record or a message map are taken where a function first refers to it. What only data and exception
    handlers name comes last, as function 0.
    """
    inside = [part for part in spans if not part.name.startswith(".text")]
    virtual = rtti.Types(program).tables
    data = sorted({at for _, at, _ in fixups} | virtual.keys())
    data = [at for at in data if any(at in part for part in inside)]
    starts = [f.rva for f in tables.functions() if any(f.rva in part for part in spans)]
    ends = {f.rva: f.rva + f.size for f in tables.functions()}
    used, held, seen = defaultdict(dict), defaultdict(list), set()
    for site, at, _ in fixups:
        if any(site in part for part in inside):
            if (place := bisect_right(data, site)) and data[place - 1] not in seen:
                held[data[place - 1]].append((site, at))
        elif (place := bisect_right(starts, site)) and site < ends[starts[place - 1]]:
            used[starts[place - 1]].setdefault(at, site)

    def follow(site: int, at: int, function: int) -> Iterator[tuple[int, int, int]]:
        yield site, at, function
        if at not in seen:
            seen.add(at)
            for inner in reversed(held[at]) if at in virtual else held[at]:
                yield from follow(*inner, function)

    for function in starts:
        needs = [(site, at) for at, site in reversed(used[function].items())]
        for site, at in sorted(needs, key=lambda need: need[1] not in virtual):
            yield from follow(site, at, function)
    for site, at, _ in fixups:
        yield from follow(site, at, 0)


def bindings(program: Pe, spans: list[Part], destinations: set[int], given: set[str],
             wanted: set[str]) -> tuple[dict[int, set[str]], dict[int, tuple[str, int]]]:
    """Symbols to define and the (name, addend) of each external target."""
    names, constants, found = sdk(program, spans)
    public = names | given
    dlls = imports(program)
    types = rtti.Types(program)
    define, local = defaultdict(set), defaultdict(list)
    toolkit_slots = {int(row["rva"], 16) for row in tsv.read(library_objects.VIRTUALS) if row["code"].startswith("SEC")}
    for row in tsv.read(model.OUTPUT):
        at, name = int(row["rva"], 16), row["name"]
        if row["scope"] != "-":
            continue
        if name in wanted and (any(at in p for p in spans) or at in toolkit_slots and "@SEC" in name):
            define[at].add(name)
        if name in public or name.startswith("__imp__"):
            # Prefer the MFC base member for a body LINK folded with an editor method.
            local[at].append((row["origin"] == "runtime", name not in names, "@CObject@@" not in name,
                              row["kind"] == "fold", len(name), name))

    external = {}
    for at in sorted(destinations | define.keys()):
        if any(at in p for p in spans):
            continue
        if at in dlls:
            external[at] = dlls[at], 0
            continue
        if not program.in_text(at):
            name = descriptor(program, types, at)
            if name in public:
                external[at] = name, 0
                continue
        # The toolbar reads a member of MFC's AUX_DATA, not the start
        # of a separate object. The SDK's own references locate the base.
        if "?afxData@@3UAUX_DATA@@A" in found.get(at - 0x50, ()):
            external[at] = "?afxData@@3UAUX_DATA@@A", 0x50
            continue
        if at in local:
            external[at] = min(local[at])[-1], 0
        elif matches := found[at] & public:
            external[at] = min(matches, key=lambda n: (len(n), n)), 0
        elif not program.in_text(at) and (name := constants.get(program.cstring(at) + b"\0")):
            external[at] = name, 0
        else:
            raise SystemExit(f"[link] no public name for a Stingray reference to {at:#x}")
    # LINK merged equal functions of several classes. The order of the objects says which one the Toolkit named.
    external.update({int(row["at"], 16): (row["name"], 0) for row in tsv.read(REQUESTS) if row["kind"] == "folded"})
    return define, external


# LINK scans Foundation before the first reference to it. Toolkit brings
# in those references and more MFC and CRT members. On the next pass LINK
# takes these members before Foundation. See library-zones.tsv.
# The Toolkit's headers request the two libraries in this order and by these names.
FOUNDATION, TOOLKIT = "sfl103.lib", "ot701.lib"
#: The library of toolkit-sections.tsv, which names the member too, by the name of the file.
LIBRARIES = {FOUNDATION: "foundation", TOOLKIT: "toolkit"}


def make(program: Pe) -> dict[str, list[coff.Coff]]:
    """The members of the two libraries: one with all that the program has, and in the Toolkit's those that only count."""
    spans = apart(parts(), program)
    objects = {name: coff.Coff(symbols=coff.signature(COMPILER)) for name in LIBRARIES}
    file_of = {library: name for name, library in LIBRARIES.items()}
    owner = {}
    for part in spans:
        library = file_of[part.library]
        obj = objects[library]
        obj.sections.append(part.section(program))
        owner[part] = library, len(obj.sections)
        if part.once:                       # the name of the section comes first, its own behind it
            obj.symbols.append(coff.Symbol(part.name, 0, len(obj.sections), 0, coff.STATIC, twin(part.once)[:18]))

    def address(rva: int) -> tuple[str, int, int]:
        for part in spans:
            if rva in part:
                library, index = owner[part]
                return library, index, rva - part.start
        return "", 0, 0

    bodies = {f.rva for f in tables.functions()}
    fixups = sorted(fields(program, spans))
    define, external = bindings(program, spans, {dest for _, dest, _ in fixups}, *callers())
    # Only references across the two archives need additional public names.
    # An interior target has an offset within its own section, just like a
    # jump across two sections of the same archive.
    for site, dest, _ in fixups:
        library, _, _ = address(dest)
        if library and library != address(site)[0] and not define.get(dest):
            define[dest] = {f"stingray_{dest:x}"}
    for row in tsv.read(REQUESTS):
        if row["kind"] in ("inline", "type", "equal"):
            define[at] = define.get(at := int(row["at"], 16), set()) | {row["name"] if row["kind"] != "equal" else f"stingray_{at:x}"}

    symbols: dict[tuple[str, int | str], coff.Symbol] = {}
    called = {int(row["at"], 16): row["name"] for row in tsv.read(REQUESTS) if row["kind"] == "site"}

    def symbol(library: str, rva: int, site: int = 0) -> coff.Symbol:
        key = library, called.get(site, rva)
        if key in symbols:
            return symbols[key]
        if site in called:
            symbols[key] = coff.Symbol(called[site], 0, 0, coff.FUNCTION_TYPE, coff.EXTERNAL)
            objects[library].symbols.append(symbols[key])
            return symbols[key]
        target, index, offset = address(rva)
        obj = objects[library]
        kind = coff.FUNCTION_TYPE if rva in bodies else 0
        if not target:
            name, _ = external[rva]
            item = coff.Symbol(name, 0, 0, kind, coff.EXTERNAL)
        elif target != library:
            item = coff.Symbol(min(define[rva]), 0, 0, kind, coff.EXTERNAL)
        else:
            names = sorted(define.get(rva, ()))
            for other in names[1:]:
                obj.symbols.append(coff.Symbol(other, offset, index, kind, coff.EXTERNAL))
            item = coff.Symbol(names[0] if names else f"stingray_{rva:x}", offset, index, kind,
                               coff.EXTERNAL if names else coff.STATIC)
        obj.symbols.append(item)
        symbols[key] = item
        return item

    for rva in sorted(define):
        if library := address(rva)[0]:
            symbol(library, rva)
    # The names that the libraries need, in their order. A request follows those of the function in front of it.
    requests = defaultdict(list)
    for row in tsv.read(REQUESTS):
        if row["kind"] == "dropped":
            requests[int(row["at"], 16)].append(row["name"])
    last = 0
    for site, dest, function in [*mentions(program, spans, fixups), (0, 0, 0)]:
        if function != last:
            for behind in sorted(at for at in requests if last <= at < (function or program.end)):
                objects[address(behind)[0]].symbols.extend(
                    coff.Symbol(name, 0, 0, 0, coff.EXTERNAL) for name in requests.pop(behind))
            last = function
        if site:
            symbol(address(site)[0], dest, site)

    # LINK merged these overrides with existing functions outside both libraries.
    # A weak alias refers to the surviving name. Its auxiliary records occupy
    # symbol indices, so the aliases come last.
    aliases = []
    toolkit = objects[TOOLKIT]
    for rva in sorted(define):
        if not address(rva)[0]:
            target = symbol(TOOLKIT, rva)
            aliases.extend((other, target) for other in sorted(define[rva]))
    places = dict(zip(map(id, toolkit.symbols), accumulate((1 + len(item.aux) // 18 for item in toolkit.symbols), initial=0)))
    counted = [f"stingray_object_{number}" for number in range(len(LIBRARIES) + 1, OBJECTS + 1)]
    toolkit.symbols.extend(coff.Symbol(name, 0, 0, 0, coff.EXTERNAL) for name in counted)
    for name, target in aliases:
        toolkit.symbols.append(coff.Symbol(name, 0, 0, 0, coff.WEAK, struct.pack("<II10x", places[id(target)], coff.ALIAS)))

    data = {part: bytearray(objects[lib].sections[index - 1].data) for part, (lib, index) in owner.items()}
    last = -4
    for site, dest, kind in fixups:
        part = next((span for span in spans if site in span), None)
        if part is None or site < last + 4 or site + 4 > part.start + len(data[part]):
            raise SystemExit(f"[link] overlapping or out-of-range Stingray relocation at {site:#x}")
        last = site
        if kind == coff.REL32 and dest in part:
            continue
        library, index = owner[part]
        target = symbol(library, dest, site)
        offset = site - part.start
        struct.pack_into("<I", data[part], offset, external[dest][1] if dest in external else 0)
        objects[library].sections[index - 1].relocations.append(coff.Relocation(offset, target, kind))
    for part, (library, index) in owner.items():
        objects[library].sections[index - 1].data = bytes(data[part])
    # Where one of the vendor's objects ends is not known. LINK met 48, so the others stand here with nothing but their mark.
    empty = [coff.Coff(symbols=[*coff.signature(COMPILER), coff.Symbol(name, 0, -1, 0, coff.EXTERNAL)]) for name in counted]
    return {FOUNDATION: [objects[FOUNDATION]], TOOLKIT: [toolkit, *empty]}


def write(folder: Path) -> None:
    files = make(original())
    count = sections = 0
    for name, members in files.items():
        stem = LIBRARIES[name]
        coff.archive(folder / name, [(f"{stem}{number or ''}.obj", obj.write()) for number, obj in enumerate(members)])
        count += sum(len(s.relocations) for s in members[0].sections)
        sections += len(members[0].sections)
    print(f"[link] Objective Toolkit and Foundation from the original editor, {sections} sections, {count:,} relocations")
