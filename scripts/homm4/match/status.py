"""homm4.match.status - the scores.

  homm4 status [summary]       per-unit table and the total; the ledger stays as it is
  homm4 status functions [FILTER...] [--unit U] [--va ADDR] [--below PCT] [--non-exact] [--cur] [--json]
                               CUR and MAX of each function; --below and --non-exact go by MAX, with --cur by CUR
  homm4 status diff [--against REF] [--unit U] [--all] [--json]
                               functions whose CUR or MAX differs from the ledger, or from that of a commit
  homm4 status check [--baseline-ref REF]
                               edits of the source that lowered a function's MAX
  homm4 status update          bank the selected ledger and, for the game, docs/scores.md and docs/todos/open-functions.md
  homm4 --image editor status update --write-readme
                               bank the editor ledger and refresh its block in README.md

    build/objdiff/report/*.json + build/gen/claims/*.tsv + config/match_baseline.tsv

The scores are those of the last `homm4 build`. A unit that this checkout has not built keeps its banked ones. `update` and `check`
refuse while a source is newer.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor

from homm4 import model
from homm4.cleanliness import scan
from homm4.compare import normalize, report
from homm4.compile import cc
from homm4.compile.claims import CLAIMS
from homm4.core import image, tables, tsv
from homm4.core.pe import Pe
from homm4.core.post_link import VIEW
from homm4.core.project import ROOT, sources
from homm4.match import ledger, open_functions, page
from homm4.match.ledger import Row
from homm4.match.page import Total, exact, percent, totals

#: Two scores closer than this are the same; the ledger keeps four decimals. One wrong byte in 4 KB is 0.0008.
EPS = 0.0001


def of_unit(unit: str) -> dict[int, tuple[str, str, float, str]]:
    """Address -> unit, name, score and source hash of every function that our object of the unit holds."""
    image = Pe(VIEW)
    names = model.Names(unit, image)
    missing = {row["function"] for row in tsv.read(normalize.FINDINGS / f"{unit}.tsv") if row["kind"] == "missing"}
    texts = {names.address(row["name"]): row["hash"] for row in tsv.read(CLAIMS / f"{unit}.tsv")}
    scores = report.functions(unit)
    titles = {function.rva: names.main(function.rva) or f"fn_{function.rva + image.base:x}"
              for function in tables.functions() if tables.unit_of(function.rva) == unit}
    if stale := [title for title in titles.values() if title not in missing and title not in scores]:
        print(f"[status] {unit} is left out: its last build does not know {stale[0]}. Build it.", file=sys.stderr)
        return {}
    return {rva: (unit, title, scores[title], texts.get(rva, "-")) for rva, title in titles.items() if title not in missing}


def current(units: list[str]) -> dict[int, tuple[str, str, float, str]]:
    """The same for several units, side by side when there are many."""
    if len(units) <= 12:
        return dict(pair for unit in units for pair in of_unit(unit).items())
    with ProcessPoolExecutor(scan.JOBS) as pool:
        return dict(pair for found in pool.map(of_unit, units, chunksize=8) for pair in found.items())


def is_built(unit: str) -> bool:
    return (report.REPORT / f"{unit}.json").is_file()


def projected(units: list[str] | None = None) -> dict[int, Row]:
    """The ledger as `update` would write it now."""
    units, before = list(sources()) if units is None else units, ledger.read()
    rows = ledger.update_rows(current([unit for unit in units if is_built(unit)]), before)
    return rows | {rva: row for rva, row in before.items() if row.unit in units and not is_built(row.unit)}


def overall_line(whole: Total) -> str:
    return (f"MAX {whole.weighted['max']:.2f}% of {whole.bytes:,} bytes; functions exact {whole.exact['max']:,}/"
            f"{whole.count:,} MAX, {whole.exact['cur']:,} CUR")


def movements(units: list[str]) -> None:
    """What a fast build changed against the ledger, and what is open. Nothing is banked.

    If the text of a function stayed and its score fell, a header or the state of the compiler moved it. MAX holds then. The
    executable needs the bytes of today, so the function is named all the same, with its CUR.
    """
    before, after, base = ledger.read(), projected(units), Pe(VIEW).base
    for unit in units:
        rows = {rva: row for rva, row in after.items() if row.unit == unit}
        count = sum(tables.unit_of(function.rva) == unit for function in tables.functions())
        finished = sum(exact(row.max) and (rva not in before or not exact(before[rva].max)) for rva, row in rows.items())
        print(f"[build] {unit}: {sum(exact(row.max) for row in rows.values())}/{count} at MAX 100"
              + (f", {finished} of them since the last banked scores" if finished else "")
              + (f"; {len(page.told()[unit])} only because the compiler counts {cc.names_more(unit)} names more in front of it, "
                 f"{cc.IN_FRONT.relative_to(ROOT)}" if cc.names_more(unit) else ""))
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
            elif not exact(new.cur):
                fell = old is not None and old.cur is not None and new.cur < old.cur - EPS
                print(f"[build]   {rva + base:#x} CUR {new.cur:.4f}  {new.name}  "
                      + (f"[FELL from {old.cur:.4f}: a header or the compiler's state moved it; `{image.command()} names-in-front {unit}` "
                         "shows whether it is the number of names]" if fell else "[MAX 100]"))


def require_build() -> None:
    done = subprocess.run(["ninja", "-f", image.path("build.ninja"), "-n", "all"], cwd=ROOT, capture_output=True, text=True)
    if done.returncode or "no work to do" not in done.stdout:
        raise SystemExit(f"[status] the scores are older than the tree: run `homm4 --image {image.KEY} build`\n"
                         + "\n".join((done.stdout + done.stderr).splitlines()[:5]))


def summary() -> int:
    rows = projected()
    whole, _, units = totals(rows)
    print("  Objective: MAX (projected; ledger unchanged)")
    print("  Unit                 Funcs (MAX 100%)   Weighted MAX")
    print("  " + "-" * 52)
    for unit, total in units.items():
        print(f"  {unit:<20} {total.exact['max']:>4}/{total.count:<4}           {total.weighted['max']:>7.2f}%")
    print("  " + "-" * 52)
    print(f"  Overall: {overall_line(whole)}")
    if units := page.told():
        print(f"  {sum(map(len, units.values()))} of them are exact only because the compiler is told how many names stood in front of "
              f"{len(units)} units: {cc.IN_FRONT.relative_to(ROOT)}")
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
        score = row.cur if args.cur else row.max
        if (args.non_exact and exact(score)) or (args.below is not None and (score or 0.0) >= args.below):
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


def update(write_readme: bool = False) -> int:
    require_build()
    before, rows = ledger.read(), projected()
    whole = totals(rows)[0]
    pages = ""
    if image.IS_GAME:
        page.write(rows)
        open_functions.write(rows)
        pages = f", {page.PAGE.relative_to(ROOT)}, {open_functions.PAGE.relative_to(ROOT)}"
    elif write_readme:
        page.write_image(image.KEY, whole)
        pages = f", {page.PAGE.relative_to(ROOT)}"
    ledger.write(rows)
    print(f"[status] baseline: {len(rows.keys() - before.keys())} added, "
          f"{sum(rva in before and row.max > before[rva].max for rva, row in rows.items())} checkpoint(s) raised, "
          f"{sum(rva in before and row.max < before[rva].max for rva, row in rows.items())} MAX reset(s) by source edit "
          f"-> {ledger.LEDGER.name} ({len(rows)} rows){pages}")
    print(f"[status] {overall_line(whole)}")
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
    one.add_argument("--cur", action="store_true", help="--below and --non-exact go by CUR instead of MAX")
    one.add_argument("--json", action="store_true")
    commands.add_parser("summary")
    one = commands.add_parser("diff")
    one.add_argument("--against", metavar="REF")
    one.add_argument("--unit", action="append")
    one.add_argument("--all", action="store_true", help="also those that are equal")
    one.add_argument("--json", action="store_true")
    commands.add_parser("check").add_argument("--baseline-ref", metavar="REF", help="compare with the ledger committed at REF")
    commands.add_parser("update").add_argument("--write-readme", action="store_true", help="also update the editor's README block")
    args = parser.parse_args(argv)
    if args.command == "functions":
        return functions(args)
    if args.command == "diff":
        return diff(args)
    if args.command == "check":
        return check(args.baseline_ref)
    return update(args.write_readme) if args.command == "update" else summary()


if __name__ == "__main__":
    raise SystemExit(main())
