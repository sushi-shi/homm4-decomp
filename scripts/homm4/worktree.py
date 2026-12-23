"""homm4 worktree - create and remove a checkout for one line of work.

    homm4 worktree new PATH -b BRANCH [--from REF]
    homm4 worktree remove PATH

`new` runs `git worktree add` and then the new checkout's own `homm4 init` and
`homm4 configure` in the new checkout's own shell, so no variable of this one
reaches it. The compilers are shared through the Nix store; build/ and the Wine
prefix are the new checkout's own. `remove` refuses uncommitted or untracked files.
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

from homm4.core.project import ROOT, SPEC

KEPT = ("HOME", "USER", "LOGNAME", "TERM", "LANG", "XDG_RUNTIME_DIR", "NIX_PATH", "SSL_CERT_FILE")


def git(folder: Path, *arguments: str) -> str:
    result = subprocess.run(["git", "-C", str(folder), *arguments], text=True, capture_output=True)
    if result.returncode:
        raise SystemExit(f"[worktree] git {' '.join(arguments)}:\n{result.stderr.strip()}")
    return result.stdout


def shell(tree: Path, *command: str) -> None:
    """Run a command in the checkout's own build shell, from a clean environment."""
    env = {name: os.environ[name] for name in KEPT if name in os.environ}
    env["PATH"] = "/run/current-system/sw/bin:/nix/var/nix/profiles/default/bin:/usr/bin:/bin"
    if subprocess.run(["nix", "develop", f"{tree}#build", "--command", *command], cwd=tree, env=env).returncode:
        raise SystemExit(f"[worktree] failed in {tree}: {' '.join(command)}")


def new(tree: Path, branch: str, start: str) -> None:
    git(ROOT, "worktree", "add", "-b", branch, str(tree), start)
    options = [part for row in SPEC["inputs"].values() if (ROOT / row["path"]).is_file()
               for part in (row["option"], str(ROOT / row["path"]))]
    shell(tree, "homm4", "init", *options)
    shell(tree, "homm4", "configure")
    print(f"[worktree] ready: cd {tree} && nix develop .#build")


def remove(tree: Path) -> None:
    if git(tree, "status", "--porcelain").strip():
        raise SystemExit(f"[worktree] {tree} has uncommitted or untracked files")
    subprocess.run(["wineserver", "-k"], env={**os.environ, "WINEPREFIX": str(tree / "build/wineprefix")},
                   check=False, stderr=subprocess.DEVNULL)
    git(ROOT, "worktree", "remove", "--force", str(tree))   # --force: ignored build/ files only


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 worktree")
    commands = parser.add_subparsers(dest="command", required=True)
    add = commands.add_parser("new")
    add.add_argument("path", type=Path)
    add.add_argument("-b", "--branch", required=True)
    add.add_argument("--from", dest="start", default="HEAD")
    commands.add_parser("remove").add_argument("path", type=Path)
    args = parser.parse_args(argv)
    tree = args.path.resolve()
    new(tree, args.branch, args.start) if args.command == "new" else remove(tree)
    return 0


if __name__ == "__main__":
    sys.exit(main())
