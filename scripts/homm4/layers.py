"""homm4.layers - the order of the package. A layer imports itself and the layers before it.

`homm4 configure` refuses to write build.ninja while an import goes backwards.
"""
from __future__ import annotations

import ast
from collections.abc import Iterator
from functools import cache
from pathlib import Path

ORDER = ("layers", "core", "init", "census", "delink", "compile", "cleanliness", "model", "compare", "match", "build", "clean", "sema", "mac", "vc6",
         "parity", "map_scripts", "evidence", "worktree", "ripple", "cli")


PACKAGE = Path(__file__).parent


def statements(body: list[ast.stmt]) -> Iterator[ast.stmt]:
    """Every statement, also inside others. An import is one, so expressions need no visit."""
    for statement in body:
        yield statement
        for part in ("body", "orelse", "finalbody", "handlers", "cases"):
            yield from statements(getattr(statement, part, ()))


@cache
def imports(file: Path) -> list[tuple[int, str]]:
    """(line, dotted name) of everything the file takes from this package."""
    found = []
    for node in statements(ast.parse(file.read_text()).body):
        if isinstance(node, ast.Import):
            found += [(node.lineno, alias.name) for alias in node.names]
        elif isinstance(node, ast.ImportFrom):
            if node.level:
                raise SystemExit(f"{file}:{node.lineno}: relative import")
            found += [(node.lineno, f"{node.module}.{alias.name}") for alias in node.names]
    return [(line, name) for line, name in found if name.startswith(PACKAGE.name + ".")]


def back_edges() -> list[str]:
    rank, found = {name: at for at, name in enumerate(ORDER)}, []
    for file in sorted(PACKAGE.glob("**/*.py")):
        own = file.relative_to(PACKAGE).parts[0].removesuffix(".py")
        if own.startswith("__"):
            continue
        for line, name in imports(file):
            layer = name.split(".")[1]
            if rank.get(layer, 99) > rank.get(own, -1):
                found.append(f"{file}:{line}: {own} imports {layer}")
    return found


def files(module: str) -> list[Path]:
    """The module's file and every file of the package it imports: what a stage's result depends on."""
    found, open_ = set(), [module]
    while open_:
        path = PACKAGE.joinpath(*open_.pop().split(".")[1:])
        for file in (path.with_suffix(".py"), path / "__init__.py", path.parent.with_suffix(".py")):
            if file.is_file() and file not in found and file != PACKAGE.with_suffix(".py"):
                found.add(file)
                open_ += [name for _, name in imports(file)]
    return sorted(found)
