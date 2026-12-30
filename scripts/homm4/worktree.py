"""homm4 worktree - create and remove a checkout for one line of work.

    homm4 worktree new PATH -b BRANCH [--from REF]
    homm4 worktree remove PATH

`new` runs `git worktree add` and then the new checkout's own `homm4 init` and
`homm4 configure` in the new checkout's own shell, so no variable of this one
reaches it. The compilers are shared through the Nix store; build/ and the Wine
prefix are the new checkout's own, except for Wine's copies of the Windows files:
546 MB that are the same everywhere and become hard links to those of this
checkout. `remove` refuses uncommitted or untracked files.
"""
from __future__ import annotations

import argparse
import filecmp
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


def share(tree: Path) -> int:
    """Replace the Windows files of the checkout's Wine prefix by links to equal ones of this checkout; the bytes saved.
    A running program keeps the file that it has open."""
    windows, saved = Path("build/wineprefix/drive_c/windows"), 0
    for ours in (ROOT / windows).rglob("*"):
        theirs = tree / windows / ours.relative_to(ROOT / windows)
        if (ours.is_symlink() or theirs.is_symlink() or not ours.is_file() or not theirs.is_file()
                or ours.stat().st_size < 16384 or ours.samefile(theirs) or not filecmp.cmp(ours, theirs, shallow=False)):
            continue
        saved += ours.stat().st_size
        link = theirs.with_name(f".{theirs.name}.link")
        link.unlink(missing_ok=True)
        os.link(ours, link)
        link.replace(theirs)
    return saved


def inputs() -> dict[str, str]:
    """Pass the staged copies through init, with any image override resolved in the calling tree."""
    options = {}
    for key, row in SPEC["inputs"].items():
        given = os.environ.get(row["env"]) if key == "retail" or "image" in row else None
        path = Path(given).expanduser().resolve() if given else ROOT / row["path"]
        if given or path.is_file():
            options[row["option"]] = str(path)
    return options


def new(tree: Path, branch: str, start: str) -> None:
    options = inputs()
    editors = {row["image"]: ["--exe", options[row["option"]]] for row in SPEC["inputs"].values()
               if "image" in row and row["option"] in options}
    for row in SPEC["inputs"].values():
        if (headers := row.get("headers")) and row["image"] in editors and (ROOT / headers["path"]).is_dir():
            editors[row["image"]] += [headers["option"], str(ROOT / headers["path"])]
    game = SPEC["inputs"]["retail"]["option"] in options
    if not game and not editors:
        raise SystemExit("[worktree] stage a game or editor executable with `homm4 init` first")
    git(ROOT, "worktree", "add", "-b", branch, str(tree), start)
    if game:
        shell(tree, "homm4", "init", *(part for pair in options.items() for part in pair))
        shell(tree, "homm4", "configure")
    for key, given in editors.items():
        shell(tree, "homm4", "--image", key, "init", *given)
        shell(tree, "homm4", "--image", key, "configure")
    share(tree)
    print(f"[worktree] ready: cd {tree} && nix develop .#build")


def remove(tree: Path, delete_branch: bool) -> None:
    if git(tree, "status", "--porcelain").strip():
        raise SystemExit(f"[worktree] {tree} has uncommitted or untracked files")
    subprocess.run(["wineserver", "-k"], env={**os.environ, "WINEPREFIX": str(tree / "build/wineprefix")},
                   check=False, stderr=subprocess.DEVNULL)
    branch = git(tree, "branch", "--show-current").strip()
    git(ROOT, "worktree", "remove", "--force", str(tree))   # --force: ignored build/ files only
    if delete_branch and branch:
        git(ROOT, "branch", "-d", branch)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="homm4 worktree")
    commands = parser.add_subparsers(dest="command", required=True)
    add = commands.add_parser("new")
    add.add_argument("path", type=Path)
    add.add_argument("-b", "--branch", required=True)
    add.add_argument("--from", dest="start", default="HEAD")
    drop = commands.add_parser("remove")
    drop.add_argument("path", type=Path)
    drop.add_argument("--delete-branch", action="store_true", help="also `git branch -d` its branch, which refuses unmerged work")
    args = parser.parse_args(argv)
    tree = args.path.resolve()
    new(tree, args.branch, args.start) if args.command == "new" else remove(tree, args.delete_branch)
    return 0


if __name__ == "__main__":
    sys.exit(main())
