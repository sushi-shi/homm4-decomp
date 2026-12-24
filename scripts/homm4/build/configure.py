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

A stage is one command with its inputs and outputs here. It writes an output
only when the bytes change, and ninja then stops there (`restat`).

`build.ninja` holds every unit. `build/fast.ninja` holds the units named with
`homm4 build --fast`: the claims of all others are files that nothing makes, so
an edited header does not compile the rest of the program.
"""
from __future__ import annotations

import argparse
import io
import json
from pathlib import Path

from homm4 import layers, model
from homm4.build import ninja_syntax
from homm4.compare import normalize, report
from homm4.compile import cc, claims
from homm4.core import post_link, project, tables, tsv
from homm4.core.project import ROOT
from homm4.delink import targets

GRAPH = ROOT / "build.ninja"
FAST = ROOT / "build/fast.ninja"
OBJDIFF = ROOT / "build/objdiff/objdiff.json"
#: Rule -> the module whose command it runs, with its option.
STAGES = {"link-view": "homm4.core.post_link", "delink": "homm4.delink.targets", "cc": "homm4.compile.cc",
          "cc-debug": "homm4.compile.cc --debug",
          "claims": "homm4.compile.claims", "model": "homm4.model", "normalize": "homm4.compare.normalize",
          "report": "homm4.compare.report"}


def name(path: Path) -> str:
    return str(Path(path).relative_to(ROOT))


def graph(units: list[str]) -> str:
    text = io.StringIO()
    ninja = ninja_syntax.Writer(text)
    code = {rule: [name(file) for file in layers.files(module.split()[0])] for rule, module in STAGES.items()}
    folder = {"cc": cc.BASE, "cc-debug": cc.DEBUG}

    ninja.comment("Written by `homm4 configure`; do not edit.")
    ninja.variable("builddir", "build")
    for rule, module in STAGES.items():
        extra = {"depfile": f"{name(folder[rule])}/$unit.obj.d", "deps": "gcc"} if rule in folder else {}
        ninja.rule(rule, f"PYTHONPATH=scripts python3 -m {module} $unit", description=f"{rule} $unit", restat=True, **extra)

    def stage(rule: str, outputs: list[Path], inputs: list[Path], unit: str = "") -> None:
        ninja.build([name(path) for path in outputs], rule, [name(path) for path in inputs], implicit=code[rule],
                    variables={"unit": unit} if unit else None)

    raw = [targets.RAW / f"{unit.unit}.obj" for unit in tables.link_order()]
    stage("link-view", [post_link.VIEW], [ROOT / project.SPEC["inputs"]["retail"]["path"], post_link.EDITS])
    stage("delink", [targets.FUNCLETS, *raw], [post_link.VIEW, tables.FUNCTIONS, tables.RELOCS, tables.LINK_ORDER])
    headers = {cc.header_of(cc.flags_of(unit), "/Yu") for unit in units} - {None}
    for unit in dict.fromkeys([*units, *map(cc.maker, sorted(headers))]):
        for rule, place in folder.items():
            read, written = (list(filter(None, [cc.header_of(cc.flags_of(unit, rule == "cc-debug"), option)]))
                             for option in ("/Yu", "/Yc"))
            stage(rule, [place / f"{unit}.obj", place / f"{unit}.obj.key", *written],
                  [project.sources()[unit].path, *read, ROOT / "config/units.toml", ROOT / "config/project.toml",
                   cc.TIMES, ROOT / "flake.nix", ROOT / "flake.lock"], unit)
    for unit in units:
        object_, record = cc.BASE / f"{unit}.obj", cc.BASE / f"{unit}.obj.key"
        stage("claims", [claims.CLAIMS / f"{unit}.tsv"],
              [object_, record, post_link.VIEW, tables.FUNCTIONS, tables.LINK_ORDER], unit)
    stage("model", [model.OUTPUT], [*(claims.CLAIMS / f"{unit}.tsv" for unit in project.sources()), post_link.VIEW,
                                    tables.FUNCTIONS, tables.LINK_ORDER, tables.RUNTIME_MAP, tables.BY_HAND, tables.FOLDS,
                                    tables.SYMBOLS / "functions.tsv", tables.SYMBOLS / "data.tsv"])
    for unit in units:
        pair = [normalize.NORMALIZED / side / f"{unit}.obj" for side in ("base", "target")]
        stage("normalize", [*pair, normalize.FINDINGS / f"{unit}.tsv"],
              [cc.BASE / f"{unit}.obj", targets.RAW / f"{unit}.obj", model.OUTPUT, targets.FUNCLETS, tables.FUNCTIONS], unit)
        stage("report", [report.REPORT / f"{unit}.json"], pair, unit)
        ninja.build(unit, "phony", name(report.REPORT / f"{unit}.json"))
    ninja.build("all", "phony", [*units, name(targets.FUNCLETS)])
    ninja.default("all")
    return text.getvalue()


def configure(fast: list[str] | None = None) -> Path:
    """Write the graph of every unit, or of the named ones; the file."""
    if problems := layers.back_edges():
        raise SystemExit("[configure] the packages of scripts/homm4 are out of order (layers.py):\n  "
                         + "\n  ".join(problems))
    known = {unit.unit for unit in tables.link_order()}
    if strangers := [unit for unit in project.sources() if unit not in known]:
        raise SystemExit(f"[configure] config/units.toml has units that link-order.tsv does not: {', '.join(strangers)}")
    if fast is None:
        units = list(project.sources())
        tsv.write_if_changed(OBJDIFF, (json.dumps({
            "build_base": False, "build_target": False, "watch_patterns": ["*.obj"], "options": report.OPTIONS,
            "units": [report.entry(unit) for unit in units]}, indent=2) + "\n").encode())
    else:
        if strangers := [unit for unit in fast if unit not in project.sources()]:
            raise SystemExit(f"[configure] config/units.toml has no unit {', '.join(strangers)}")
        # A unit that was never compiled has no claims yet: it joins this once.
        units = [unit for unit in project.sources() if unit in fast or not (claims.CLAIMS / f"{unit}.tsv").is_file()]
    path = GRAPH if fast is None else FAST
    tsv.write_if_changed(path, graph(units).encode())
    return path


def main(argv: list[str] | None = None) -> int:
    argparse.ArgumentParser(prog="homm4 configure", description=__doc__,
                            formatter_class=argparse.RawDescriptionHelpFormatter).parse_args(argv)
    configure()
    print(f"configure: {len(project.sources())} VC6 units -> {GRAPH.relative_to(ROOT)} + {OBJDIFF.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
