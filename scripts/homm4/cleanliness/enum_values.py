"""homm4.cleanliness.enum_values - the names and the bare numbers of the source by value and by the place that takes them, for
`homm4 enums`.

    build/shared/values/ (enum_sites.py) ------+--> homm4 enums --by-value, --value N, --duplicates, --cross-file, --mixed
    the texts, for the lines that are shown ---+--> build/gen/enums/     names.tsv, places.tsv, numbers.tsv
    config/reviews/value-places.tsv <--> homm4 enums --write             what somebody decided about each place

A place is a destination: a member, a parameter, a result, a variable, an array. A value and a place together make a group, with the
names and the bare numbers that bring this value there. A domain is an enumeration, or the constants or the macros of one scope of a
file. Two things are leads: names of two domains in a group, and a name beside a bare number. Neither is a proof.

Every bare number is counted once, by CLASSES, also a 0 and a 1. Nothing is left out for being small or for having a verdict.

A row of the table is a place with one value: the names that bring it there, how many bare numbers do, the verdict and why. The last two
are written by hand. A place that gets another name or one more bare number after its verdict becomes `check`, which counts as none.
"""
from __future__ import annotations

import json
import re
import sys
from collections import Counter, defaultdict
from functools import cache
from typing import NamedTuple

from homm4.cleanliness import enum_sites, scan
from homm4.core import cpp_tokens, image, tables, tsv
from homm4.core.project import ROOT

REPORTS = ROOT / image.path("build/gen/enums")
TABLE = ROOT / image.path("config/reviews/value-places.tsv")
#: What somebody decided about the bare numbers of a place.
VERDICTS = {
    "named": "each has its name now, or there was none without one",
    "partly": "some have it; why says what keeps the others",
    "no name": "a kind of thing for which there is no name; why says what the value means",
    "library": "a value of Windows, DirectX, Miles, Bink or the libraries of VC6, whose headers have no name for it",
    "type": "an int that should be an enumeration; why has the witness",
    "original": "a name fits, but with it a function is not the original's",
    "number": "a counter, an id, a flag, a start value",
    "amount": "how many, how much, how long",
    "geometry": "a place or a size on the screen or on the map",
    "length": "the elements of an array",
    "version": "of a file or a part of it, without a name",
    "index": "a place in a list",
    "arithmetic": "part of a calculation",
    "transport": "the place carries anything",
    "coincidence": "the name that has this value there means something else",
}
UNDECIDED = ("", "check")
#: A place that takes values of more domains than this says nothing about any of them: a general argument of a dialog.
TRANSPORT = 6
SMALL = (-1, 0, 1, 2, 3)
#: The last word of a place that measures or counts something, which the name beside a number says well enough.
AMOUNT = re.compile(r"(^|_)(count|size|length|total|amount|percent(age)?|delay|time|duration|cost|price|offset|index|experience|gold|"
                    r"alpha|opacity|red|green|blue|angle|radius|distance|speed|seed|points|days?|turns?|minimum|maximum|min|max|chance|"
                    r"value|weight|charges|compare)(_|$)")
#: What a bare number is, in the order in which a site with several places takes it.
MET, FITS, UNNAMED = "a name brings the same value there", "a domain of the place has the value", "tested, and nobody has a name for it"
MET_NUMBER, NONE = "a name, but it counts or measures", "tested only with 0 or -1"
#: What stands in front of a number that is no expression.
CLAIMED = re.compile(r"^\s*(VA|VA_AT|DATA_AT|#\s*line|#\s*define)\b|\)\s*(const\s*)?=\s*$")
VERSION = re.compile(r"(^|_)version(_|$)")
CLASSES = {
    MET: "read these first",
    FITS: "the place has the type of an enumeration, or takes its variables or other values of it by name",
    UNNAMED: "somebody asks with == or a case which value it is, like a kind of thing",
    NONE: "whether there is something at all; -1 and 0 for `none` have no name here",
    "version": "of a file or a part of it; the names stand in map_version.h, saved_game_version.h and in the sources",
    MET_NUMBER: "a name brings the same value, and the place is one of the next four",
    "number": "somebody adds to it, multiplies or counts it up",
    "amount": "the name of the place says count, size, cost, time and the like",
    "geometry": "a place or a size on the screen or on the map",
    "length": "the elements of an array",
    "transport": f"the place takes values of more than {TRANSPORT} domains, or belongs to a template",
    "bits": "",
    "index": "a fixed place in a list whose places have no names",
    "table": "a column that has numbers alone",
    "only stored": "stored or passed, and nobody asks which value it is",
    "library": "an argument or a result of Windows, MFC or the library, without a name anywhere",
    "assert": "in an assert, whose text or length the debug build proves",
    **enum_sites.OTHERS,
}


class Name(NamedTuple):
    kind: str
    name: str
    domain: str
    value: int | None
    file: str
    line: int


class Site(NamedTuple):
    file: str
    line: int
    column: int
    role: str
    asserted: bool
    text: str           # of a bare number as it is written, else ""

    def place(self) -> str:
        return f"{self.file}:{self.line}"


class Group(NamedTuple):
    value: int
    key: str
    names: dict[str, set[Site]]
    numbers: set[Site]

    def files(self) -> int:
        return len({site.file for sites in (self.numbers, *self.names.values()) for site in sites})


@cache
def lines(file: str) -> list[str]:
    return (ROOT / file).read_text("latin-1").split("\n")


@cache
def own(file: str) -> bool:
    """A file of the selected program: of the editor only its own folders."""
    return image.own(ROOT / file)


class Values:
    """The facts of all units together."""

    def __init__(self):
        self.names: dict[str, Name] = {}
        self.shown: dict[str, list[str]] = {}
        self.errors, joins, counted, facts = [], defaultdict(set), set(), enum_sites.every()
        for unit in facts:
            for usr, row in unit["names"].items():
                if usr not in self.names or self.names[usr].value is None:
                    self.names[usr] = Name(*row)
            self.shown |= unit["shown"]
            self.errors += unit["errors"]
            counted |= set(unit["counted"])
            for one, other in unit["joins"]:
                joins[one].add(other)
        self.joins = {one: next(iter(others)) for one, others in joins.items() if len(others) == 1}
        self.counted = {self.final(key) for key in counted}
        self.groups: dict[tuple[str, int], Group] = {}
        self.uses = defaultdict(set)                        # name -> its sites
        self.numbers = defaultdict(set)                     # (file, line, column, value, text) -> (role, place, in an assert)
        self.domains = defaultdict(set)                     # place -> the domains whose names go there
        self.fed = defaultdict(set)                         # place -> the enumerations whose variables go there
        self.unknown = Counter()                            # a constant whose value clang does not know -> its uses
        for unit in facts:
            for usr, _, file, line, column, asserted, role, key in unit["uses"]:
                name, site, key = self.names[usr], Site(file, line, column, role, asserted, ""), self.final(key)
                self.uses[usr].add(site)
                if name.value is None:
                    self.unknown[usr] += 1
                elif key:
                    self.group(key, name.value).names.setdefault(usr, set()).add(site)
                    self.domains[key].add(name.domain)
            for key, domains in unit["fed"].items():
                self.fed[self.final(key)] |= set(domains)
            for value, text, file, line, column, asserted, role, key in unit["numbers"]:
                key = self.final(key)
                self.numbers[file, line, column, value, text].add((role, key, asserted))
                if key:
                    self.group(key, value).numbers.add(Site(file, line, column, role, asserted, text))
        self.tested = defaultdict(set)                      # place -> the values that somebody asks for
        for (key, value), group in self.groups.items():
            if any(site.role in ("switch", "compare") for sites in (group.numbers, *group.names.values()) for site in sites):
                self.tested[key].add(value)
        self.members = defaultdict(set)                     # (domain, value) -> names
        for usr, name in self.names.items():
            self.members[name.domain, name.value].add(usr)
        self.labels = self.told_apart()                     # place -> how it is called

    def told_apart(self) -> dict[str, str]:
        """`local draw::count` is a name of several functions: then the file stands behind it, and `#2` for the next one in the file."""
        first, called = {}, defaultdict(list)
        for (key, _), group in self.groups.items():
            place = min(site[:3] for sites in (group.numbers, *group.names.values()) for site in sites)
            first[key] = min(place, first.get(key, place))
        for key in first:
            called[self.describe(key)].append(key)
        labels, count = {}, Counter()
        for text, keys in called.items():
            for key in sorted(keys, key=first.get):
                label = text if len(keys) == 1 else f"{text} in {first[key][0].rpartition('/')[2]}"
                count[label] += 1
                labels[key] = label if count[label] == 1 else f"{label}#{count[label]}"
        return labels

    def final(self, key: str) -> str:
        """The place that this one is only another name of."""
        base, *behind = key.split("\t", 1)
        for _ in range(8):
            if (other := self.joins.get(base)) is None:
                break
            base, *more = other.split("\t", 1)
            behind = [*more, *behind]
        return "\t".join([base, *behind])

    def group(self, key: str, value: int) -> Group:
        return self.groups.setdefault((key, value), Group(value, key, {}, set()))

    # what a place is ----------------------------------------------------------------------------------------------------

    def show(self, key: str) -> str:
        return self.labels[key]

    def describe(self, key: str) -> str:
        base, *behind = key.split("\t")
        what, text, *_ = self.shown[base]
        if not behind:
            return f"{what} {text}"
        *rows, last = behind
        which = {enum_sites.LENGTH.strip(): "length", enum_sites.DIMENSION.strip(): "index"}.get(last, f"column {last}")
        return f"{which} of {text}{''.join(rows)}"

    @cache
    def nature(self, key: str) -> str:
        """`kind`, or why the place is probably none. It hides nothing."""
        base, *behind = key.split("\t")
        what, text, type_, _ = self.shown[base]
        owner, _, last = text.removesuffix("()").rpartition("::")
        last = re.sub(r".*[(/]|\)$", "", last)
        if VERSION.search(last) and not behind:
            return "version"
        if len(self.domains[key]) > TRANSPORT or self.shown[base][3] == "template":
            return "transport"
        if behind:
            return "length" if behind[-1] == enum_sites.LENGTH.strip() else "kind"
        if type_ or what == "enumeration":
            return "kind"
        if scan.MEASURE.search(last) or any(scan.GEOMETRY.match(part) for part in re.split(r"::|\(", owner)):
            return "geometry"
        return "number" if base in self.counted else "amount" if AMOUNT.search(last) else "kind"

    def fitting(self, group: Group) -> list[str]:
        """The names that this value has in the domains of its place, where no name brings it."""
        if group.names or self.nature(group.key) != "kind" or self.shown[group.key.split("\t")[0]][3]:
            return []
        type_ = self.shown[group.key.split("\t")[0]][2] if "\t" not in group.key else ""
        domains = {type_} if type_ else self.domains[group.key] | self.fed[group.key]
        if len(domains) > TRANSPORT:
            return []
        return sorted(usr for domain in domains if ": constants" not in domain and not domain.endswith(": macros")
                      for usr in self.members[domain, group.value])

    def sort(self, value: int, sites: set[tuple]) -> tuple[str, str]:
        """(what a bare number is by CLASSES, its place)"""
        found = [("assert" if asserted else self.what(value, role, key) if key else role, key) for role, key, asserted in sites]
        order = list(CLASSES)
        return min(found, key=lambda one: (order.index(one[0]), one[1]))

    def what(self, value: int, role: str, key: str) -> str:
        group, nature = self.groups[key, value], self.nature(key)
        beside = {site.role for sites in group.names.values() for site in sites}
        if role == "mask" and not beside & {"mask", "store"}:
            return "bits"
        if role == "table" and role not in beside:
            return "table" if not self.fitting(group) else FITS
        if nature != "kind":
            return MET_NUMBER if group.names and nature not in ("transport", "version") else nature
        if group.names:
            return MET
        if self.fitting(group):
            return FITS
        if self.shown[key.split("\t")[0]][3] == "library":
            return "library"
        if "\t" in key:
            return "index"
        asked = self.tested.get(key, set())
        return "only stored" if not asked else NONE if asked in ({0}, {-1}) else UNNAMED

    def mixed(self, group: Group) -> bool:
        """A bare number stands in the code where a name is there for it."""
        general = bool(group.names) and self.nature(group.key) in ("transport", "version")
        return any(not site.asserted and (general or self.what(group.value, site.role, group.key) in (MET, FITS, MET_NUMBER))
                   for site in group.numbers)

    # what goes out ------------------------------------------------------------------------------------------------------

    def mine(self, group: Group) -> bool:
        """The editor reads files of the game, too; a group between these alone is the game's."""
        return image.IS_GAME or any(own(site.file) for sites in (group.numbers, *group.names.values()) for site in sites)

    def leads(self) -> list[Group]:
        """The groups with names of two domains or with a bare number, those that could be a kind and those of many files first."""
        found = [group for group in self.groups.values() if self.mine(group)
                 and (group.numbers or len({self.names[usr].domain for usr in group.names}) > 1)]
        rank = {"kind": 0, "version": 1, "transport": 3}
        return sorted(found, key=lambda group: (rank.get(self.nature(group.key), 2), -group.files(), -len(group.numbers),
                                                self.show(group.key), group.value))

    def known(self) -> dict[int, list[str]]:
        """Value -> its names: of the editor those that it declares or uses in its own files."""
        found = defaultdict(list)
        for usr, name in self.names.items():
            declared = "/" in name.file and own(name.file)                      # a header of a library has no folder
            if name.value is not None and (declared or any(own(site.file) for site in self.uses[usr])):
                found[name.value].append(usr)
        return found

    def bare(self) -> dict[tuple, set[tuple]]:
        return {site: roles for site, roles in self.numbers.items() if own(site[0])}


def unseen(values: Values) -> int:
    """The numbers of the text that clang does not show, without those of claims, macros and `= 0` of a pure function."""
    seen = Counter((file, line, text.lstrip("-~")) for file, line, _, _, text in values.numbers)
    found = Counter()
    for _, files in enum_sites.owners().values():
        for path in files:
            if not own(str(path.relative_to(ROOT))):
                continue
            text, line, at = path.read_text("latin-1"), 1, 0
            for token in cpp_tokens.tokens(text):
                if token.kind == "number" and enum_sites.parsed(token.text) is not None:
                    line, at = line + text.count("\n", at, token.start), token.start
                    if not CLAIMED.search(text[text.rfind("\n", 0, at) + 1:at]):
                        found[str(path.relative_to(ROOT)), line, token.text] += 1
    return sum((found - seen).values())


def record(values: Values, group: Group) -> dict:
    def sites(found: set[Site]) -> list[str]:
        return [f"{site.place()} {site.role}{' in an assert' * site.asserted}" for site in sorted(found)]

    return {"value": group.value, "place": values.show(group.key), "nature": values.nature(group.key), "files": group.files(),
            "names": {f"{values.names[usr].domain}: {values.names[usr].name}": sites(found) for usr, found in sorted(group.names.items())},
            "fits": [f"{values.names[usr].domain}: {values.names[usr].name}" for usr in values.fitting(group)] if group.numbers else [],
            "numbers": sites(group.numbers)}


def write(values: Values, leads: list[Group]) -> None:
    known = values.known()
    tsv.write(REPORTS / "names.tsv", ["value", "kind", "name", "domain", "file", "line", "uses", "files"],
              [(value, name.kind, name.name, name.domain, name.file, name.line, len(sites), len({site.file for site in sites}))
               for value in sorted(known) for name, sites in sorted((values.names[usr], values.uses[usr]) for usr in known[value])])
    rows = [record(values, group) for group in leads]
    tsv.write(REPORTS / "places.tsv", ["files", "value", "place", "nature", "names", "fits", "numbers"],
              [(row["files"], row["value"], row["place"], row["nature"],
                " | ".join(f"{name} {', '.join(sites)}" for name, sites in row["names"].items()), " | ".join(row["fits"]),
                ", ".join(row["numbers"])) for row in rows])
    found = []
    for (file, line, column, value, text), sites in sorted(values.bare().items()):
        class_, key = values.sort(value, sites)
        source = lines(file)[line - 1].strip().replace("\t", " ")
        found.append((file, line, column, value, text, class_, values.show(key) if key else "", source))
    tsv.write(REPORTS / "numbers.tsv", ["file", "line", "column", "value", "text", "class", "place", "source"], found)


def reviewed(values: Values, leads: list[Group]) -> tuple[list[tuple], dict[tuple, tuple[str, str]], list[str]]:
    """The rows of the table, (place, value) -> verdict and why, and a line for each verdict that became `check` or lost its place. One that
    is named goes silently: the place has one name now and no bare number."""
    old = {(row["place"], int(row["value"])): row for row in tables.rows(TABLE)}
    for (place, value), row in old.items():
        if row["verdict"] not in (*UNDECIDED, *VERDICTS):
            raise SystemExit(f"[enums] {TABLE.relative_to(ROOT)}: {place} = {value}: {row['verdict']!r} is none of {', '.join(VERDICTS)}")
    here = {(values.show(group.key), group.value) for group in leads}
    moved = defaultdict(list)                               # another place of the same name came or went, and the file behind it with it
    for (place, value), row in old.items():
        if (place, value) not in here:
            moved[re.sub(r" in [\w.]+(#\d+)?$", "", place), value].append(row)
    rows, found, lines = [], {}, []
    for group in leads:
        place = values.show(group.key), group.value
        names, bare = sorted({values.names[usr].name for usr in group.names}), len({site[:3] for site in group.numbers})
        row = old.get(place)
        if row is None and len(moved[values.describe(group.key), group.value]) == 1:
            row = moved[values.describe(group.key), group.value].pop()
        verdict, why = (row["verdict"], row["why"]) if row else ("", "")
        if verdict not in UNDECIDED:
            changes = [f"{name} is new" for name in names if name not in row["names"].split()]
            if bare > int(row["bare"]):
                changes.append(f"{bare} bare number{'s' * (bare > 1)} instead of {row['bare']}")
            if changes:
                why = f"{', '.join(changes)}; it was {verdict}{': ' * bool(why)}{why}"
                verdict = "check"
                lines.append(f"{place[0]} = {place[1]}: {why}")
        found[group.key, group.value] = verdict, why
        rows.append((*place, " ".join(names) or "-", bare, verdict, why))
    lines += [f"{row['place']} = {row['value']} is gone; its verdict was {row['verdict']}{': ' * bool(row['why'])}{row['why']}"
              for group in moved.values() for row in group if row["verdict"] not in (*UNDECIDED, "named")]
    return sorted(rows), found, lines


def write_table(rows: list[tuple]) -> None:
    banner = (f"Written by `{image.command()} enums --write`: every place that gets a bare number, or one value by names of two domains,\n"
              "docs/cleanup/enums-constants.md. Only `verdict` and `why` are written by hand, and the command keeps them.\n"
              "Empty: nobody has decided. `check`: another name or one more bare number came after the verdict.")
    tsv.write(TABLE, ["place", "value", "names", "bare", "verdict", "why"], rows, banner)


def tally(verdicts: list[str]) -> str:
    counts = Counter(verdicts)
    judged = sum(count for verdict, count in counts.items() if verdict not in UNDECIDED)
    return (f"{judged:,} judged, {counts['']:,} without a verdict, {counts['check']:,} to check"
            + "".join(f"{', ' if at else ': '}{count:,} {verdict}" for at, (verdict, count) in
                      enumerate((verdict, count) for verdict, count in counts.most_common() if verdict not in UNDECIDED)))


def open_places() -> int:
    """The places without a verdict, one line for each."""
    values = Values()
    leads = values.leads()
    _, verdicts, _ = reviewed(values, leads)
    for group in leads:
        verdict, why = verdicts[group.key, group.value]
        if verdict in UNDECIDED:
            sites = sorted(group.numbers) or sorted(site for found in group.names.values() for site in found)
            print(f"{values.show(group.key)} = {group.value}: {len(group.numbers)} bare; {sites[0].place()}" + f"; {why}" * bool(why))
    print(f"[enums] {len(leads):,} places: {tally([verdict for verdict, _ in verdicts.values()])}")
    return 0


def rewrite() -> None:
    values = Values()
    rows, _, lines = reviewed(values, values.leads())
    for line in lines:
        print(f"[enums] {line}", file=sys.stderr)
    write_table(rows)
    print(f"[enums] {TABLE.relative_to(ROOT)}: {len(rows):,} places: {tally([row[4] for row in rows])}")


def show_group(values: Values, group: Group, verdict: tuple[str, str] = ("", "")) -> None:
    def sites(found: set[Site]) -> None:
        tables = Counter(site.file for site in found if site.role == "table")
        for file, count in sorted(tables.items()):
            first = min(site.line for site in found if site.file == file and site.role == "table")
            print(f"        {file}:{first}  table{f', {count} times from here on' * (count > 1)}  {lines(file)[first - 1].strip()}")
        others = {(site.file, site.line, site.role, site.asserted) for site in found if site.role != "table"}
        for file, line, role, asserted in sorted(others):
            print(f"        {file}:{line}  {role}{' in an assert' * asserted}  {lines(file)[line - 1].strip()}")

    nature = values.nature(group.key)
    print(f"{group.files():3} files  {group.value}  {values.show(group.key)}" + f"  [{nature}]" * (nature != "kind")
          + (f"  {verdict[0]}{': ' * bool(verdict[1])}{verdict[1]}" if verdict[0] else "  no verdict"))
    for usr, found in sorted(group.names.items(), key=lambda row: values.names[row[0]]):
        print(f"    {values.names[usr].name}  {values.names[usr].domain}")
        sites(found)
    if group.numbers:
        fits = ", ".join(f"{values.names[usr].name} of {values.names[usr].domain}" for usr in values.fitting(group))
        print("    bare" + f"; the place has {fits}" * bool(fits))
        sites(group.numbers)


def table(values: Values) -> None:
    """The bare numbers by what they are, the small ones in columns of their own."""
    counts = defaultdict(Counter)
    for (*_, value, _), sites in values.bare().items():
        counts[values.sort(value, sites)[0]][value if value in SMALL else None] += 1
    print(f"  {'Bare numbers':<44}" + "".join(f"{value:>7}" for value in SMALL) + f"{'others':>8}{'all':>8}")
    for class_ in CLASSES:
        if row := counts[class_]:
            print(f"  {class_:<44}" + "".join(f"{row[value]:>7}" for value in (*SMALL,)) + f"{row[None]:>8}{sum(row.values()):>8}")
    whole = sum(counts.values(), Counter())
    print(f"  {'all':<44}" + "".join(f"{whole[value]:>7}" for value in SMALL) + f"{whole[None]:>8}{sum(whole.values()):>8}")


def run(args) -> int:
    values = Values()
    leads = values.leads()
    write(values, leads)
    if values.errors:
        print(f"[enums] clang refuses {len(values.errors)} places: {', '.join(sorted(values.errors)[:3])}", file=sys.stderr)
    _, verdicts, _ = reviewed(values, leads)
    leads.sort(key=lambda group: verdicts[group.key, group.value][0] not in UNDECIDED)          # what nobody has judged first
    if args.cross_file or args.mixed or args.place or args.min_files is not None:
        return show_places(values, leads, verdicts, args)
    return show_values(values, leads, verdicts, args)


def show_places(values: Values, leads: list[Group], verdicts: dict[tuple, tuple[str, str]], args) -> int:
    least = args.min_files if args.min_files is not None else 1 if args.place else 2
    leads = [group for group in leads if group.files() >= least and (not args.value or group.value in args.value)
             and (not args.mixed or values.mixed(group)) and (not args.place or args.place in values.show(group.key))
             and (not args.open or verdicts[group.key, group.value][0] in UNDECIDED)]
    if args.json:
        print(json.dumps([record(values, group) | dict(zip(("verdict", "why"), verdicts[group.key, group.value])) for group in leads],
                         indent=1))
        return 0
    if args.summary:
        spread(values, leads)
    else:
        for group in leads:
            show_group(values, group, verdicts[group.key, group.value])
    natures = Counter(values.nature(group.key) for group in leads)
    small = sum(group.value in SMALL for group in leads)
    print(f"[enums] {len(leads)} places in {least} or more files, {small} of them with a value from -1 to 3: "
          + ", ".join(f"{count} {nature}" for nature, count in natures.most_common()))
    print(f"[enums] {tally([verdicts[group.key, group.value][0] for group in leads])}")
    return 0


def spread(values: Values, leads: list[Group]) -> None:
    """How many places there are, by what comes together there and by the number of files."""
    counts, steps = defaultdict(Counter), {10: "10 or more", 5: "5 to 9", 2: "2 to 4", 1: "one"}
    for group in leads:
        domains = len({values.names[usr].domain for usr in group.names})
        what = ("a name and a bare number" if group.names else "a bare number, the place has a name" if values.fitting(group)
                else "bare numbers alone") if group.numbers else "names of two domains"
        step = next(step for step in steps if group.files() >= step)
        counts[what][step] += 1
        if group.numbers and domains > 1:
            counts["  of these with names of two domains"][step] += 1
    print(f"  {'Places by the number of files':<44}" + "".join(f"{text:>12}" for text in steps.values()) + f"{'all':>8}")
    for what in ("names of two domains", "a name and a bare number", "  of these with names of two domains",
                 "a bare number, the place has a name", "bare numbers alone"):
        print(f"  {what:<44}" + "".join(f"{counts[what][step]:>12,}" for step in steps) + f"{sum(counts[what].values()):>8,}")


def show_values(values: Values, leads: list[Group], verdicts: dict[tuple, tuple[str, str]], args) -> int:
    known, places, bare = values.known(), defaultdict(list), defaultdict(list)
    for group in leads:
        places[group.value].append(group)
    for (file, line, column, value, text), sites in sorted(values.bare().items()):
        bare[value].append((file, line, values.sort(value, sites)))
    shown = [value for value in sorted({*known, *bare}) if (not args.value or value in args.value)
             and (not args.duplicates or len({values.names[usr].domain for usr in known.get(value, ())}) > 1)]
    rows = []
    for value in shown:
        two = [group for group in places[value] if len({values.names[usr].domain for usr in group.names}) > 1]
        met = [group for group in places[value] if group.names and group.numbers]
        names = known.get(value, [])
        rows.append({"value": value, "domains": len({values.names[usr].domain for usr in names}), "names": names,
                     "two domains meet": len(two), "a name meets a number": len(met), "bare": len(bare[value])})
    if args.json:
        print(json.dumps([row | {"names": [values.names[usr]._asdict() for usr in row["names"]],
                                 "places": [record(values, group) for group in places[row["value"]]]} for row in rows], indent=1))
        return 0
    if not args.summary:
        for row in rows:
            print(f"{row['value']}: {len(row['names'])} names of {row['domains']} domains, {row['bare']} bare numbers; at "
                  f"{row['two domains meet']} places two domains meet, at {row['a name meets a number']} a name and a number")
            for name, usr in sorted((values.names[usr], usr) for usr in row["names"]):
                print(f"    {name.name}  {name.domain}  {name.file}:{name.line}  {len(values.uses[usr])} uses in "
                      f"{len({site.file for site in values.uses[usr]})} files")
            if args.value:
                for class_ in CLASSES:
                    if found := [(file, line) for file, line, (one, _) in bare[row["value"]] if one == class_]:
                        print(f"  {class_}: {len(found)}")
                        for file, line in found:
                            print(f"        {file}:{line}  {lines(file)[line - 1].strip()}")
                for group in places[row["value"]]:
                    if group.names:
                        show_group(values, group, verdicts[group.key, group.value])
    if not args.value:
        table(values)
    print(f"[enums] {len(rows)} values with {sum(len(row['names']) for row in rows):,} names, "
          f"{sum(row['domains'] > 1 for row in rows)} of them named in more than one domain, and {sum(row['bare'] for row in rows):,} bare "
          f"numbers; at {sum(row['two domains meet'] for row in rows)} places two domains bring the same value, at "
          f"{sum(row['a name meets a number'] for row in rows)} a name and a bare number")
    print(f"[enums] {sum(len(places[value]) for value in shown):,} places: "
          f"{tally([verdicts[group.key, group.value][0] for value in shown for group in places[value]])}")
    if not args.value:
        print(f"[enums] {unseen(values)} numbers stand where clang shows none; {len(values.unknown)} constants get their value in the "
              f"running program. {REPORTS.relative_to(ROOT)}/ has names.tsv, places.tsv and numbers.tsv")
    return 0
