"""homm4.match.status - the scores.

  homm4 status [summary]       per-unit table and the total; the ledger stays as it is
  homm4 status functions [FILTER...] [--unit U] [--va ADDR] [--below PCT] [--non-exact] [--json]
                               CUR and MAX of each function; --below and --non-exact go by CUR
  homm4 status diff [--against REF] [--unit U] [--all] [--json]
                               functions whose CUR or MAX differs from the ledger, or from that of a commit
  homm4 status check [--baseline-ref REF]
                               edits of the source that lowered a function's MAX
  homm4 status update          bank the scores: config/match_baseline.tsv and docs/scores.md. Nothing else
                               writes them

    build/objdiff/report/*.json + build/gen/claims/*.tsv + config/match_baseline.tsv

The scores are those of the last `homm4 build`. A unit that this checkout has not built keeps its banked ones. `update` and `check`
refuse while a source is newer.
"""
from __future__ import annotations

import argparse
import json
import math
import subprocess
from collections import Counter, defaultdict

from homm4 import model
from homm4.compare import normalize, report
from homm4.compile.claims import CLAIMS
from homm4.core import hold, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources
from homm4.match import ledger
from homm4.match.ledger import Row

PAGE = ROOT / "docs/scores.md"
#: Two scores closer than this are the same; the ledger keeps four decimals. One wrong byte in 4 KB is 0.0008.
EPS = 0.0001
#: Units of the program itself and of zlib, which we compile. The other libraries come as objects.
COUNTED = ("-", "zlib")


def exact(score: float | None) -> bool:
    return score is not None and score >= 100.0 - 1e-6


def percent(score: float) -> str:
    """Rounded down: 100.00 is only what is exact."""
    return f"{math.floor(score * 100 + 1e-4) / 100:.2f}"


def current(units: list[str]) -> dict[int, tuple[str, str, float, str]]:
    """Address -> unit, name, score and source hash of every function that our objects hold."""
    image, found = Pe(VIEW), {}
    inside = defaultdict(list)
    for function in tables.functions():
        inside[tables.unit_of(function.rva)].append(function.rva)
    for unit in units:
        names = model.Names(unit, image)
        missing = {row["function"] for row in tsv.read(normalize.FINDINGS / f"{unit}.tsv") if row["kind"] == "missing"}
        texts = {names.address(row["name"]): row["hash"] for row in tsv.read(CLAIMS / f"{unit}.tsv")}
        scores = report.functions(unit)
        titles = {rva: names.main(rva) or f"fn_{rva + image.base:x}" for rva in inside[unit]}
        if stale := [title for title in titles.values() if title not in missing and title not in scores]:
            print(f"[status] {unit} is left out: its last build does not know {stale[0]}. Build it.")
            continue
        found |= {rva: (unit, title, scores[title], texts.get(rva, "-")) for rva, title in titles.items()
                  if title not in missing}
    return found


def is_built(unit: str) -> bool:
    return (report.REPORT / f"{unit}.json").is_file()


def projected(units: list[str] | None = None) -> dict[int, Row]:
    """The ledger as `update` would write it now."""
    units, before = list(sources()) if units is None else units, ledger.read()
    rows = ledger.update_rows(current([unit for unit in units if is_built(unit)]), before)
    return rows | {rva: row for rva, row in before.items() if row.unit in units and not is_built(row.unit)}


class Total:
    """Functions and bytes of some units, weighted by size."""

    def __init__(self, rows: dict[int, Row], rvas: list[int]):
        sizes = {function.rva: function.size for function in tables.functions()}
        self.count, self.bytes = len(rvas), sum(sizes[rva] for rva in rvas)
        scored = [(rows[rva], sizes[rva]) for rva in rvas if rva in rows]
        self.exact = {key: sum(exact(getattr(row, key)) for row, _ in scored) for key in ("cur", "max")}
        self.weighted = {key: sum((getattr(row, key) or 0.0) * size for row, size in scored) / self.bytes
                         for key in ("cur", "max")}


def totals(rows: dict[int, Row]) -> tuple[Total, dict[str, Total]]:
    """(the program, each unit with source)"""
    libraries = {unit.unit: unit.lib for unit in tables.link_order()}
    inside = defaultdict(list)
    for function in tables.functions():
        inside[tables.unit_of(function.rva)].append(function.rva)
    program = [rva for unit, rvas in inside.items() if libraries[unit] in COUNTED for rva in rvas]
    return Total(rows, program), {unit: Total(rows, inside[unit]) for unit in inside if unit in sources()}


def overall_line(whole: Total) -> str:
    return (f"MAX {whole.weighted['max']:.2f}% of {whole.bytes:,} bytes; functions exact {whole.exact['max']:,}/"
            f"{whole.count:,} MAX, {whole.exact['cur']:,} CUR")


def movements(units: list[str]) -> None:
    """What a fast build changed against the ledger, and what is open. Nothing is banked.

    If the text of a function stayed and its score fell, the state of the compiler moved. MAX holds then, and nothing is told.
    """
    before, after, base = ledger.read(), projected(units), Pe(VIEW).base
    for unit in units:
        rows = {rva: row for rva, row in after.items() if row.unit == unit}
        count = sum(tables.unit_of(function.rva) == unit for function in tables.functions())
        finished = sum(exact(row.max) and (rva not in before or not exact(before[rva].max)) for rva, row in rows.items())
        print(f"[build] {unit}: {sum(exact(row.max) for row in rows.values())}/{count} at MAX 100"
              + (f", {finished} of them since the last banked scores" if finished else ""))
        for rva, new in rows.items():
            old, note = before.get(rva), ""
            if new.cur is None:
                note = "our object does not hold it any more"
            elif old and new.max > old.max + EPS:
                note = f"up from {percent(old.max)}"
            elif old and new.max < old.max - EPS:
                note = f"its text changed, before {percent(old.max)}"
            if not exact(new.max) or new.cur is None:
                print(f"[build]   {rva + base:#x} {percent(new.max):>6}  {new.name}{f'  [{note}]' if note else ''}")


def require_build() -> None:
    done = subprocess.run(["ninja", "-n", "all"], cwd=ROOT, capture_output=True, text=True)
    if done.returncode or "no work to do" not in done.stdout:
        raise SystemExit("[status] the scores are older than the tree: run `homm4 build`\n"
                         + "\n".join((done.stdout + done.stderr).splitlines()[:5]))


def summary() -> int:
    rows = projected()
    whole, units = totals(rows)
    print("  Objective: MAX (projected; ledger unchanged)")
    print("  Unit                 Funcs (MAX 100%)   Weighted MAX")
    print("  " + "-" * 52)
    for unit, total in units.items():
        print(f"  {unit:<20} {total.exact['max']:>4}/{total.count:<4}           {total.weighted['max']:>7.2f}%")
    print("  " + "-" * 52)
    print(f"  Overall: {overall_line(whole)}")
    return 0


def functions(args: argparse.Namespace) -> int:
    base, picked = Pe(VIEW).base, []
    if strangers := set(args.unit or ()) - set(sources()):
        raise SystemExit(f"[status] config/units.toml has no unit {', '.join(sorted(strangers))}")
    named = args.unit
    if not named and args.va:
        named = sorted({tables.unit_of(va if va < base else va - base) for va in args.va} & set(sources()))
    for rva, row in projected(named).items():
        if (args.unit and row.unit not in args.unit) or (args.va and rva + base not in args.va and rva not in args.va):
            continue
        if args.filter and not any(text in f"{row.unit} {row.name}" for text in args.filter):
            continue
        if (args.non_exact and exact(row.cur)) or (args.below is not None and (row.cur or 0.0) >= args.below):
            continue
        picked.append((rva, row))
    if args.json:
        print(json.dumps([{"rva": f"{rva:#x}", "va": f"{rva + base:#x}", "unit": row.unit, "fn": row.name,
                           "cur": row.cur, "max": row.max} for rva, row in picked], indent=1))
        return 0
    print(f"  {'VA':<10} {'CUR':>7} {'MAX':>7}  unit  function")
    for rva, row in picked:
        now = "MISSING" if row.cur is None else percent(row.cur)
        print(f"  {rva + base:#x}   {now:>7} {percent(row.max):>7}  {row.unit}  {row.name}")
    print(f"  {len(picked)} functions")
    if waiting := {unit for unit in named or sources() if not is_built(unit)}:
        banked = waiting & {row.unit for row in ledger.read().values()}
        print(f"  Not built here: {len(waiting):,}, of these {len(banked):,} with banked scores, which count above. "
              "`homm4 build --fast UNIT` builds one.")
    return 0


def diff(args: argparse.Namespace) -> int:
    before, after = ledger.at(args.against) if args.against else ledger.read(), projected()
    if args.unit:
        before, after = ({rva: row for rva, row in rows.items() if row.unit in args.unit} for rows in (before, after))
    counts, shown = Counter(), []
    for rva in sorted(before.keys() | after.keys()):
        old, new = before.get(rva), after.get(rva)
        change = ("new" if old is None else "removed" if new is None
                  else "improved" if (new.cur or 0) > (old.cur or 0) + EPS or new.max > old.max + EPS
                  else "regressed" if (new.cur or 0) < (old.cur or 0) - EPS or new.max < old.max - EPS else "equal")
        counts[change] += 1
        if change == "equal" and not args.all:
            continue
        shown.append({"rva": f"{rva:#x}", "change": change, "unit": (new or old).unit, "fn": (new or old).name}
                     | {key: row and {"cur": row.cur, "max": row.max} for key, row in (("before", old), ("after", new))})
        if not args.json:
            was, now = ("-" if row is None else f"{percent(row.cur or 0)}/{percent(row.max)}" for row in (old, new))
            print(f"  {change:<9} {was:>13} -> {now:<13}  {(new or old).unit}  {(new or old).name}")
    if args.json:
        print(json.dumps(shown, indent=1))
        return 0
    print("[status] CUR/MAX: " + ", ".join(f"{count} {change}" for change, count in counts.items()))
    return 0


def check(ref: str | None) -> int:
    require_build()
    before, count = ledger.at(ref) if ref else ledger.read(), 0
    for rva, new in projected().items():
        old = before.get(rva)
        if old is None or new.src_hash == old.src_hash or new.max >= old.max - EPS:
            continue
        kind = "RESET" if old.cur is not None and abs((new.cur or 0) - old.cur) <= EPS else "CHANGED-CUR"
        count += 1
        print(f"[status] {kind} SOURCE-EDIT MAX DROP {new.unit} {new.name}: {percent(old.max)}% -> {percent(new.max)}%")
    print(f"[status] {count} changed functions score below their earlier text" if count else
          f"[status] no source edit lowered MAX ({len(before)} banked functions)")
    return 0


def page(rows: dict[int, Row]) -> str:
    whole, units = totals(rows)
    lines = ["<!-- Written by `homm4 status update`; do not edit. -->", "# Scores", "",
             f"**Heroes of Might and Magic IV Complete 3.0: {whole.weighted['max']:.2f}% matched (MAX)**", "",
             f"- Functions exact: {whole.exact['max']:,} / {whole.count:,}",
             f"- Weighted by size over {whole.bytes:,} bytes of code. CUR {whole.exact['cur']:,} exact "
             f"({whole.weighted['cur']:.2f}%).",
             f"- Units with source: {len(units)} / {sum(unit.lib in COUNTED for unit in tables.link_order())}", "",
             "| Unit | Functions exact MAX | Fuzzy MAX | Fuzzy CUR |", "|:---|---:|---:|---:|"]
    lines += [f"| `{unit}` | {total.exact['max']} / {total.count} | {total.weighted['max']:.2f}% | "
              f"{total.weighted['cur']:.2f}% |" for unit, total in units.items()]
    return "\n".join(lines) + "\n"


def update() -> int:
    require_build()
    before, rows = ledger.read(), projected()
    ledger.write(rows)
    tsv.write_if_changed(PAGE, page(rows).encode())
    print(f"[status] baseline: {len(rows.keys() - before.keys())} added, "
          f"{sum(rva in before and row.max > before[rva].max for rva, row in rows.items())} checkpoint(s) raised, "
          f"{sum(rva in before and row.max < before[rva].max for rva, row in rows.items())} MAX reset(s) by source edit "
          f"-> {ledger.LEDGER.name} ({len(rows)} rows), {PAGE.relative_to(ROOT)}")
    print(f"[status] {overall_line(totals(rows)[0])}")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 status", description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command")
    one = commands.add_parser("functions")
    one.add_argument("filter", nargs="*")
    one.add_argument("--unit", action="append")
    one.add_argument("--va", action="append", type=lambda text: int(text, 16))
    one.add_argument("--below", type=float, metavar="PCT")
    one.add_argument("--non-exact", action="store_true")
    one.add_argument("--cur", action="store_true", help="--below and --non-exact go by CUR, as they do without it")
    one.add_argument("--json", action="store_true")
    commands.add_parser("summary")
    one = commands.add_parser("diff")
    one.add_argument("--against", metavar="REF")
    one.add_argument("--unit", action="append")
    one.add_argument("--all", action="store_true", help="also those that are equal")
    one.add_argument("--json", action="store_true")
    commands.add_parser("check").add_argument("--baseline-ref", metavar="REF", help="compare with the ledger committed at REF")
    commands.add_parser("update").add_argument("--write-readme", action="store_true", help="README.md is written without it, too")
    args = parser.parse_args(argv)
    if args.command == "functions":
        return functions(args)
    if args.command == "diff":
        return diff(args)
    if args.command in ("check", "update"):
        hold.refuse(f"`homm4 status {args.command}`", "`homm4 status functions --unit UNIT` shows the scores of a unit.")
        return check(args.baseline_ref) if args.command == "check" else update()
    return summary()


if __name__ == "__main__":
    raise SystemExit(main())
