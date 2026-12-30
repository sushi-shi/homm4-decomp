"""homm4.clean.editor - the campaign editor's part of the source branch: its build files and its tables.

Every table and every list of units is read for one image, so this runs as a process of the image `editor`. homm4.clean.source starts it
and takes what it writes into build/editor/clean/tree/.

    link.prepare, the first half of `homm4 --image editor link` --> build/editor/clean/link/campaign_editor.rsp, *.lib, *.obj
        |  what LINK would read is taken from there, so a change of the link needs none here
        +-- the units and their order --------------> src/campaign_editor/CMakeLists.txt
        +-- the libraries of our units -------------> the same
        +-- Objective Toolkit and Foundation -------> cmake/campaign_editor/toolkit-*.tsv     (homm4.core.cut)
    config/retail/editor/source-times.tsv ----------> cmake/campaign_editor/build-times.tsv
    config/exact/editor/*.tsv ----------------------> cmake/campaign_editor/exact-link/, cmake/campaign_editor/names-in-front.tsv

None of them holds a part of the original. The editor's own copy of Objective Toolkit, its pictures and its type library come out of the
reader's campaign_editor.exe.
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from collections import Counter
from dataclasses import dataclass, field
from pathlib import Path

from homm4.build import link
from homm4.clean import build_files
from homm4.compile import cc
from homm4.core import coff, cut, image, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, SPEC, includes, sources

KEY = "editor"
WORK = ROOT / "build/editor/clean"
#: What the parent takes, and what this process lets the link prepare.
TREE, PREPARED = WORK / "tree", WORK / "link"
#: The folder of the editor's sources, headers and tables, and the target that builds it.
NAME, TARGET = "campaign_editor", "CampaignEditor"
TABLES = f"cmake/{NAME}"
#: Another compiler than the game's: the variable of CMake with its folder, and the folder on drive C:, as homm4.core.wine has it.
COMPILERS = {"msvc6-sp3": "HOMM4_MSVC_SP3_DIR", "msvc5.0-rtm": "HOMM4_MSVC5_DIR"}
#: The name of what stands in an unnamed namespace has the folder and the time of the build in it.
UNNAMED = re.compile(r"\?%|\?A0x")


@dataclass
class Line:
    """What LINK reads for the editor, in its order."""
    options: list[str] = field(default_factory=list)
    units: list[str] = field(default_factory=list)              # and the files of sources that are no units
    libraries: list[str] = field(default_factory=list)          # as they stand there: `zlib.lib`, `winmm.lib`, `stingray.obj`
    ours: dict[str, list[str]] = field(default_factory=dict)    # library -> the units that we compile for it
    cut: dict[str, coff.Coff] = field(default_factory=dict)     # `library/member` -> an object out of the original


def prepared() -> Line:
    """The line of `homm4 --image editor link`, from the files that it writes for LINK. Here they go into a folder of their own."""
    if absent := [unit for unit in sources() if not (cc.BASE / f"{unit}.obj").is_file()]:
        raise SystemExit(f"[clean] {len(absent)} units of the editor were never compiled, `homm4 --image {KEY} build` first: {' '.join(absent[:8])}")
    if old := link.stale():
        raise SystemExit(f"[clean] {len(old)} objects of the editor are older than their sources, `homm4 --image {KEY} build` first: "
                         + " ".join(old[:8]))
    shutil.rmtree(PREPARED, ignore_errors=True)
    link.FOLDER, link.IMAGE = PREPARED, PREPARED / link.IMAGE.name
    link.prepare(False)
    line, loose = Line(), {path.name: path for path in PREPARED.glob("*.obj")}
    for word in link.IMAGE.with_suffix(".rsp").read_text().splitlines():
        name = word.replace("\\", "/").rpartition("/")[2]
        if word.startswith("/"):
            line.options.append(word)
        elif "\\" in word:
            line.units.append(Path(name).stem)
        elif name in loose and (source := next((ROOT / "src" / NAME).glob(f"{Path(name).stem}.c*"), None)):
            line.units.append(source.name)
        elif not name.endswith(".res"):
            line.libraries.append(word)
            if name in loose:
                line.cut[name] = coff.Coff.read(loose[name])
    for path in sorted(PREPARED.glob("*.lib")):
        members = dict(coff.members(path))
        if all(Path(member).stem in sources() for member in members):
            line.ours[path.name] = [Path(member).stem for member in members]
        else:
            line.cut |= {f"{path.name}/{member}": coff.Coff.parse(body, member) for member, body in members.items()}
    return line


# The libraries out of the original

def place(section: coff.Section, program: Pe) -> str:
    """Where the program has the bytes of a section, apart from the fields that LINK fills in (the column of homm4.core.cut)."""
    if not section.data:
        return cut.ZERO
    if section.name == ".drectve":
        return f'"{section.data.decode("latin-1")}"'
    starts = [0, *(fixup.offset + 4 for fixup in section.relocations)]
    ends = [*(fixup.offset for fixup in section.relocations), section.size]
    length, start = max((end - start, start) for start, end in zip(starts, ends))
    if not length:
        return cut.FILLED

    def bare(data: bytes) -> bytes:
        data = bytearray(data)
        for fixup in section.relocations:
            data[fixup.offset:fixup.offset + 4] = bytes(4)
        return bytes(data)

    wanted, ours = section.data[start:start + length], bare(section.data)
    for part in program.sections:
        stored, at = program.data[part.raw:part.raw + part.stored], -1
        while (at := stored.find(wanted, at + 1)) >= 0:
            first = part.rva + at - start
            if first >= part.rva and first + section.size <= part.end and bare(program.read(first, section.size)) == ours:
                return f"{first:#x}"
    raise SystemExit(f"[clean] the section {section.name} of a library is not in the original: a table cannot say where to take it from")


def cut_tables(objects: dict[str, coff.Coff], program: Pe) -> dict[str, tuple[list[str], list[tuple], str]]:
    """The three tables of homm4.core.cut."""
    sections, names, fields = [], [], []
    for object_name, object_ in objects.items():
        first, number = len(sections), {symbol: at for at, symbol in enumerate(object_.symbols)}
        index = {at: symbol for at, symbol in getattr(object_, "by_index").items()}
        for section in object_.sections:
            sections.append((object_name, section.name, place(section, program), f"{section.size:#x}", f"{section.flags:#x}"))
            fields += [(len(sections), f"{fixup.offset:#x}", number[fixup.symbol], fixup.kind,
                        f"{int.from_bytes(section.data[fixup.offset:fixup.offset + 4], 'little'):#x}") for fixup in section.relocations]
        for symbol in object_.symbols:
            if UNNAMED.search(symbol.name):
                raise SystemExit(f"[clean] {object_name} needs {symbol.name}, which has another name in each build")
            weak = symbol.storage == coff.WEAK
            names.append((object_name, symbol.name, first + symbol.section if symbol.section > 0 else symbol.section, f"{symbol.value:#x}",
                          symbol.type, symbol.storage, number[index[int.from_bytes(symbol.aux[:4], "little")]] if weak else "-",
                          "-" if weak or not symbol.aux else symbol.aux.hex()))
    about = ("Objective Toolkit and the Foundation Library, which the original was linked with and which nobody can compile: the build cuts them\n"
             "out of your campaign_editor.exe (tools/heroes4/cut.py). ")
    return {
        cut.SECTIONS: (["object", "section", "place", "size", "flags"], sections, about + "Here is where they stand.\n"
                       "object: the library and its member. place: the address in the program, without 0x400000; `-` for zeros, `fields` where\n"
                       "toolkit-fields.tsv has every byte. size and flags: as in the header of a section."),
        cut.NAMES: (["object", "name", "section", "value", "type", "storage", "alias_of", "record"], names, about + "Here is what they define and need,\n"
                    "in the order in which the linker looks for it. section: the row of toolkit-sections.tsv, from 1; 0 for a name that the\n"
                    "linker has to find elsewhere. A name `stingray_...` is one of ours, for a place without a name.\n"
                    "alias_of: the name of the same object, counted from 0, that stands for this one. record: what an object says of a section of\n"
                    "its own: length, relocations, lines, checksum, number and kind."),
        cut.FIELDS: (["section", "offset", "name", "kind", "addend"], fields, about + "Here are the fields\n"
                     "of four bytes that the linker has to fill in again. section: the row of toolkit-sections.tsv, from 1. name: that of the same\n"
                     "object in toolkit-names.tsv, counted from 0. kind: 6 for an address, 20 for a distance. addend: what is added to it."),
    }


def verified(line: Line, program: Pe) -> None:
    """The tables have to give the files that our own link reads, byte for byte."""
    out = WORK / "back"
    shutil.rmtree(out, ignore_errors=True)
    for file in cut.write(TREE / TABLES, program, out):
        if (out / file).read_bytes() != (PREPARED / file).read_bytes():
            raise SystemExit(f"[clean] {out / file} is not the file that the link reads, {PREPARED / file}")
    sections = [section for object_ in line.cut.values() for section in object_.sections]
    print(f"[clean] {', '.join(path.name for path in sorted(out.iterdir()))}: {len(sections)} sections and "
          f"{sum(len(section.relocations) for section in sections):,} fields, by tables the same as ours")


# CMake

def compiled(target: str, units: list[str]) -> list[str]:
    """The sources of a target with their flags, and the compiler. One target has one, so units of another one get a target of their own."""
    default = SPEC["toolchain"]["default"]
    groups = Counter(sources()[unit].compiler if unit in sources() else default for unit in units)
    lines = []
    for number, (compiler, _) in enumerate(groups.most_common()):
        own = [unit for unit in units if (sources()[unit].compiler if unit in sources() else default) == compiler]
        name = f"{target}_{number + 1}" if number else target
        if number:
            lines += ["", f"add_library({name} OBJECT)"]
        lines += build_files.compile_calls(name, own, ROOT / "src" / NAME)
        if compiler != default:
            lines.append(f"heroes4_compiler({name} {COMPILERS[compiler]} {compiler})")
        lines.append(f"heroes4_mfc({name})")
        if number:
            lines.append(f'target_sources({target} PRIVATE "$<TARGET_OBJECTS:{name}>")')
    return lines


def cmake(line: Line) -> bytes:
    targets = {file: f"editor_{Path(file).stem}" for file in line.ours}
    lines = [f"# {build_files.WRITTEN}", "", "# The campaign editor. It is linked with MFC, and with Objective Toolkit out of your campaign_editor.exe.",
             f"set(CAMPAIGN_EDITOR_CUT {' '.join(dict.fromkeys(name.partition('/')[0] for name in line.cut))})",
             f'include("${{PROJECT_SOURCE_DIR}}/cmake/{NAME}.cmake")', "",
             "set(HEROES4_INCLUDES", *(f'  "${{PROJECT_SOURCE_DIR}}/{folder.relative_to(ROOT)}"' for folder in includes()), ")"]
    for file, units in line.ours.items():
        lines += ["", f"add_library({targets[file]} STATIC)", *compiled(targets[file], units), f"heroes4_library({targets[file]} {Path(file).stem})"]
    options = [option.lower() for option in line.options if not option.startswith(("/OUT:", "/MAP:")) and option not in ("/NOLOGO", "/MACHINE:IX86")]
    if options != build_files.OPTIONS_OF_LINK:
        print(f"[clean] the editor's options of LINK are not the game's: {' '.join(options)}")
    libraries = [targets.get(file) or (f"${{HEROES4_CUT}}/{file}" if file in line.cut else file) for file in line.libraries]
    lines += ["", "# The sources in the order in which the original was linked.", f"add_executable({TARGET})", *compiled(TARGET, line.units), "",
              f"heroes4_resources({TARGET} {NAME}.rc)", f"heroes4_link({TARGET}", "  OPTIONS " + " ".join(options), "  LIBRARIES",
              *(f"    {library}" for library in libraries), ")", ""]
    return "\n".join(lines).encode()


def main() -> None:
    """Write the tree."""
    program = Pe(VIEW)
    if program.data != (ROOT / image.pin()["path"]).read_bytes():
        raise SystemExit("[clean] the editor has edits made after its link: tools/compare.py has to undo them, and does not know of any")
    line = prepared()
    files = {f"src/{NAME}/CMakeLists.txt": cmake(line)}
    for name, (header, rows, about) in cut_tables(line.cut, program).items():
        files[f"{TABLES}/{name}"] = build_files.table(header, rows, about)
    clocks = [(f"{row['unit']}.cpp", row["second"]) for row in tsv.read(cc.TIMES)]
    files[f"{TABLES}/build-times.tsv"] = build_files.table(["file", "second"], [*clocks, (link.IMAGE.name, program.stamp)],
        "When the original campaign editor was compiled and linked, in seconds since 1970, as cmake/build-times.tsv has it for the game.")
    files |= build_files.exact_tables(f"{TABLES}/exact-link") | build_files.in_front(TABLES)
    shutil.rmtree(TREE, ignore_errors=True)
    for name, data in files.items():
        tsv.write_if_changed(TREE / name, data)
    verified(line, program)


def files() -> dict[str, bytes]:
    """For the process of the game: what the one of the editor writes."""
    if subprocess.run([sys.executable, "-c", "from homm4.clean import editor; editor.main()"], env={**os.environ, image.ENV: KEY},
                      check=False).returncode:
        raise SystemExit("[clean] the campaign editor's part was not made")
    return {str(path.relative_to(TREE)): path.read_bytes() for path in sorted(TREE.rglob("*")) if path.is_file()}
