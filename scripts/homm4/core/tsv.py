"""homm4.core.tsv - the one table format: `#` banner lines, a header row, tab-separated rows."""
from __future__ import annotations

import os
from collections.abc import Iterable
from pathlib import Path


def read(path: Path) -> list[dict[str, str]]:
    """The rows. A missing header or a row of another width is an error."""
    return parse(Path(path).read_text(), str(path))


def parse(text: str, path: str) -> list[dict[str, str]]:
    header, rows = None, []
    for number, line in enumerate(text.splitlines(), 1):
        if line.startswith("#") or not line:
            continue
        fields = line.split("\t")
        if header is None:
            header = fields
        elif len(fields) != len(header):
            raise ValueError(f"{path}:{number}: {len(fields)} fields, the header has {len(header)}")
        else:
            rows.append(dict(zip(header, fields)))
    if header is None:
        raise ValueError(f"{path}: no header row")
    return rows


def write(path: Path, header: list[str], rows: Iterable[Iterable[object]], banner: str = "") -> bool:
    """Write the table; true when its content changed. The banner is plain text."""
    lines = [f"# {line}".rstrip() for line in banner.splitlines()]
    lines += ["\t".join(header), *("\t".join(map(str, row)) for row in rows)]
    return write_if_changed(path, ("\n".join(lines) + "\n").encode())


def write_if_changed(path: Path, data: bytes) -> bool:
    """Replace the file in one step, and only when the content differs, so
    that ninja's `restat` stops at an unchanged output."""
    path = Path(path)
    if path.is_file() and path.read_bytes() == data:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    fresh = path.with_name(f".{path.name}.{os.getpid()}.new")     # `homm4 sema` may run beside a build
    fresh.write_bytes(data)
    fresh.replace(path)
    return True
