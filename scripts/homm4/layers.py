"""homm4.layers - the order of the package. A layer imports itself and the layers before it.

`homm4 configure` refuses to write build.ninja while an import goes backwards.
"""
from __future__ import annotations

import ast
from pathlib import Path

ORDER = ("layers", "core", "init", "census", "delink", "compile", "model", "compare", "match", "build", "sema",
         "worktree", "cli")


def back_edges(package: Path) -> list[str]:
    rank, found = {name: at for at, name in enumerate(ORDER)}, []
    for file in sorted(package.glob("**/*.py")):
        own = file.relative_to(package).parts[0].removesuffix(".py")
        if own.startswith("__"):
            continue
        for node in ast.walk(ast.parse(file.read_text())):
            names = []
            if isinstance(node, ast.Import):
                names = [alias.name for alias in node.names]
            elif isinstance(node, ast.ImportFrom):
                names = [f"{node.module}.{alias.name}" for alias in node.names]
                if node.level:
                    found.append(f"{file}:{node.lineno}: relative import")
            for name in names:
                head, _, rest = name.partition(".")
                layer = rest.partition(".")[0]
                if head == package.name and rank.get(layer, 99) > rank.get(own, -1):
                    found.append(f"{file}:{node.lineno}: {own} imports {layer}")
    return found
