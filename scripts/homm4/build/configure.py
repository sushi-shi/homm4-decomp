"""homm4.build.configure - the graph of the build, as build.ninja.

    heroes4.exe --[link-view]--> link_view.exe --[delink]--> raw/U.obj, funclets.tsv
                                        \\                          |
    source --[cc]--> base/U.obj --[claims]--> claims/U.tsv         |
                         |                        |                |
                         |      names ------> [model]              |
                         |                        |                |
                         +--------------> [normalize] <------------+
                                              |
                                          [report] --> report/U.json

    source --[cc-debug]--> build/debug/U.obj      only when `homm4 sema shape` asks for it

A unit that is all data ends with its claims: `homm4 link` shows whether it is right.

A stage is one command with its inputs and outputs here. It writes an output
only when the bytes change, and ninja then stops there (`restat`).

`build.ninja` holds every unit. `build/fast.ninja` holds the units named with
`homm4 build --fast`: the claims of all others are files that nothing makes, so
an edited header does not compile the rest of the program. The model does
without the claims of units that were never compiled here.
"""
from __future__ import annotations

import argparse
import io
import json
import re
from pathlib import Path

from homm4 import layers, model
from homm4.build import ninja_syntax
from homm4.compare import normalize, report
from homm4.compile import cc, claims, placements
from homm4.core import coff, image, post_link, project, tables, tsv
from homm4.core.project import ROOT
from homm4.delink import targets

GRAPH = ROOT / image.path("build.ninja")
FAST = ROOT / image.path("build/fast.ninja")
OBJDIFF = ROOT / image.path("build/objdiff/objdiff.json")
#: Rule -> the module whose command it runs, with its option.
STAGES = {"link-view": "homm4.core.post_link", "delink": "homm4.delink.targets", "cc": "homm4.compile.cc",
          "cc-debug": "homm4.compile.cc --debug",
          "claims": "homm4.compile.claims", "model": "homm4.model", "normalize": "homm4.compare.normalize",
          "report": "homm4.compare.report"}


def name(path: Path) -> str:
    return str(Path(path).relative_to(ROOT))


def is_compiled(unit: str) -> bool:
    return (claims.CLAIMS / f"{unit}.tsv").is_file()


def neighbours(units: list[str]) -> list[str]:
    """The units, never compiled here, that own what the original's objects of these units refer to: the source with the claim, or for
    a function that a header defines the unit where it stands."""
    new = [unit for unit in project.sources() if unit not in units and not is_compiled(unit)]
    if not new:
        return []
    owner = {rva: unit for unit, source in project.sources().items() for rva in model.claims_of(source.path)}
    found = set()
    for unit in filter(tables.has_code, units):
        for symbol in coff.Coff.read(targets.RAW / f"{unit}.obj").symbols:
            if match := re.fullmatch(r"(fn|data)_([0-9a-f]+)", symbol.name):
                rva = int(match[2], 16) - 0x400000
                found.add(owner.get(rva) or (tables.unit_of(rva) if match[1] == "fn" else unit))
    return [unit for unit in new if unit in found]


def graph(units: list[str]) -> str:
    text = io.StringIO()
    ninja = ninja_syntax.Writer(text)
    code = {rule: [name(file) for file in layers.files(module.split()[0])] for rule, module in STAGES.items()}
    folder = {"cc": cc.BASE, "cc-debug": cc.DEBUG}

    ninja.comment("Written by `homm4 configure`; do not edit.")
    ninja.variable("builddir", "build" if image.IS_GAME else f"build/{image.KEY}")
    # A graph names its own image even when ninja inherits the selection of a different one.
    chosen = f"{image.ENV}={image.KEY} "
    for rule, module in STAGES.items():
        extra = {"depfile": f"{name(folder[rule])}/$unit.obj.d", "deps": "gcc"} if rule in folder else {}
        ninja.rule(rule, f"{chosen}PYTHONPATH=scripts python3 -m {module} $unit $told", description=f"{rule} $unit", restat=True, **extra)
    # Tables that somebody keeps by hand or imports: another image may not have them yet (homm4.core.tables.rows).
    optional = set() if image.IS_GAME else {post_link.EDITS, cc.TIMES, tables.BY_HAND, tables.SMARTHEAP, tables.FOLDS,
                                            tables.SYMBOLS / "functions.tsv", tables.SYMBOLS / "data.tsv", placements.TABLE,
                                            placements.BY_HAND}
    optional.add(tables.NUMBERS)

    def stage(rule: str, outputs: list[Path], inputs: list[Path], unit: str = "", **more: str) -> None:
        inputs = [path for path in inputs if path not in optional or path.is_file()]
        ninja.build([name(path) for path in outputs], rule, [name(path) for path in inputs], implicit=code[rule],
                    variables={"unit": unit, **more} if unit else None)

    raw = [targets.RAW / f"{unit.unit}.obj" for unit in tables.link_order()]
    stage("link-view", [post_link.VIEW], [ROOT / image.pin()["path"], post_link.EDITS])
    stage("delink", [targets.FUNCLETS, *raw],
          [post_link.VIEW, tables.FUNCTIONS, tables.RELOCS, tables.LINK_ORDER, tables.NUMBERS, tables.RUNTIME_MAP])
    headers = {cc.header_of(cc.flags_of(unit), "/Yu") for unit in units} - {None}
    for unit in dict.fromkeys([*units, *map(cc.maker, sorted(headers))]):
        for rule, place in folder.items():
            read, written = (list(filter(None, [cc.header_of(cc.flags_of(unit, rule == "cc-debug"), option)]))
                             for option in ("/Yu", "/Yc"))
            # Another number in the table is another command, so ninja compiles that unit again and no other one.
            told = {"told": f"--names-in-front {cc.names_more(unit)}"} if rule == "cc" and cc.names_more(unit) else {}
            stage(rule, [place / f"{unit}.obj", place / f"{unit}.obj.key", *written],
                  [project.sources()[unit].path, *read, project.MANIFEST, ROOT / "config/project.toml",
                   cc.TIMES, ROOT / "flake.nix", ROOT / "flake.lock"], unit, **told)
    for unit in units:
        object_, record = cc.BASE / f"{unit}.obj", cc.BASE / f"{unit}.obj.key"
        stage("claims", [claims.CLAIMS / f"{unit}.tsv"],
              [object_, record, post_link.VIEW, tables.FUNCTIONS, tables.LINK_ORDER, *([] if image.IS_GAME else [placements.TABLE, placements.BY_HAND])], unit)
    known = [unit for unit in project.sources() if unit in units or is_compiled(unit)]
    stage("model", [model.OUTPUT], [*(claims.CLAIMS / f"{unit}.tsv" for unit in known), post_link.VIEW, tables.FUNCTIONS,
                                    tables.LINK_ORDER, tables.RUNTIME_MAP, tables.BY_HAND, tables.SMARTHEAP, tables.FOLDS,
                                    tables.SYMBOLS / "functions.tsv", tables.SYMBOLS / "data.tsv",
                                    *([] if image.IS_GAME else [placements.TABLE, placements.BY_HAND])])
    for unit in units:
        if not tables.has_code(unit):
            ninja.build(unit, "phony", name(claims.CLAIMS / f"{unit}.tsv"))
            continue
        pair = [normalize.NORMALIZED / side / f"{unit}.obj" for side in ("base", "target")]
        stage("normalize", [*pair, normalize.FINDINGS / f"{unit}.tsv"],
              [cc.BASE / f"{unit}.obj", targets.RAW / f"{unit}.obj", model.OUTPUT, targets.FUNCLETS, tables.FUNCTIONS], unit)
        stage("report", [report.REPORT / f"{unit}.json"], pair, unit)
        ninja.build(unit, "phony", name(report.REPORT / f"{unit}.json"))
    ninja.build("objects", "phony", [name(cc.BASE / f"{unit}.obj") for unit in units])
    if not image.IS_GAME:
        # Placements need the objects, the editor's own claims and the view of its original program.
        ninja.build("placements-inputs", "phony", [name(claims.CLAIMS / f"{unit}.tsv") for unit in units])
    ninja.build("all", "phony", [*units, name(targets.FUNCLETS)])
    ninja.default("all")
    return text.getvalue()


def configure(fast: list[str] | None = None) -> Path:
    """Write the graph of every unit, or of the named ones; the file."""
    if problems := layers.back_edges():
        raise SystemExit("[configure] the packages of scripts/homm4 are out of order (layers.py):\n  "
                         + "\n  ".join(problems))
    known = {unit.unit for unit in tables.link_order()} | tables.vendor_units().keys()
    if strangers := [unit for unit in project.sources() if unit not in known]:
        raise SystemExit(f"[configure] {project.MANIFEST.name} has units that link-order.tsv does not: {', '.join(strangers)}")
    if fast is None:
        units = list(project.sources())
        tsv.write_if_changed(OBJDIFF, (json.dumps({
            "build_base": False, "build_target": False, "watch_patterns": ["*.obj"], "options": report.OPTIONS,
            "units": [report.entry(unit) for unit in units if tables.has_code(unit)]}, indent=2) + "\n").encode())
    else:
        if strangers := [unit for unit in fast if unit not in project.sources()]:
            raise SystemExit(f"[configure] {project.MANIFEST.name} has no unit {', '.join(strangers)}")
        units = [unit for unit in project.sources() if unit in fast]
    path = GRAPH if fast is None else FAST
    tsv.write_if_changed(path, graph(units).encode())
    return path


def main(argv: list[str] | None = None) -> int:
    argparse.ArgumentParser(prog="homm4 configure", description=__doc__,
                            formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    configure()
    print(f"configure: {len(project.sources())} units -> {GRAPH.relative_to(ROOT)} + {OBJDIFF.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
