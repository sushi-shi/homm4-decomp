"""homm4.core.fetched - headers that a program needs and that are not ours to publish.

    [inputs.*.headers] of config/project.toml   parts     folders of public repositories at pinned commits: files as they are
                                                blocks    files of which only the blocks `#ifdef NAME` are taken: they go into the
                                                          file of that name in the part in front, behind the line they stood behind
                                                without   lines that a file has not in the version we need
        --> `path`, with a folder for each `into`, and a digest over all files

Standard library and git, and nothing of homm4: the source branch gets this file as tools/heroes4/fetched.py (homm4.clean.source).

The digest is that of `sha256sum` over the output of `sha256sum`, with the paths in the order of their bytes:

    find -type f -printf '%P\\n' | LC_ALL=C sort | xargs -d '\\n' sha256sum | sha256sum
"""
from __future__ import annotations

import difflib
import hashlib
import io
import re
import shutil
import subprocess
import tarfile
import tempfile
from pathlib import Path

OPEN, CLOSE = re.compile(rb"\s*#\s*if(def|ndef)?\b"), re.compile(rb"\s*#\s*endif\b")


def digest(folder: Path) -> str:
    names = sorted(path.relative_to(folder).as_posix().encode() for path in folder.rglob("*") if path.is_file())
    lines = (b"%s  %s\n" % (hashlib.sha256((folder / name.decode()).read_bytes()).hexdigest().encode(), name) for name in names)
    return hashlib.sha256(b"".join(lines)).hexdigest()


def git(folder: Path, *arguments: str) -> bytes:
    try:
        return subprocess.run(["git", "-C", str(folder), *arguments], check=True, stdout=subprocess.PIPE).stdout
    except (OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"[headers] git {arguments[0]}: {error}") from None


def files_of(part: dict) -> dict[str, bytes]:
    """Name -> bytes: of the pinned commit only the files that are asked for."""
    with tempfile.TemporaryDirectory() as name:
        folder = Path(name)
        git(folder, "init", "--quiet", "--bare")
        for key, value in (("url", part["url"]), ("promisor", "true"), ("partialclonefilter", "blob:none")):
            git(folder, "config", f"remote.origin.{key}", value)
        git(folder, "fetch", "--quiet", "--depth", "1", "--filter=blob:none", "origin", part["commit"])
        archive = git(folder, "archive", "--format=tar", f"{part['commit']}:{part['folder']}", *part["names"], *part.get("blocks", {}).get("names", []))
    with tarfile.open(fileobj=io.BytesIO(archive)) as files:
        return {member.name: files.extractfile(member).read() for member in files if member.isfile()}


def with_blocks(text: bytes, other: bytes, name: str) -> bytes:
    """The text with the other's blocks `#ifdef NAME`, each behind the line that it follows there."""
    start, rest, blocks, depth = re.compile(rb"\s*#\s*ifdef\s+%s\b" % name.encode()), [], [], 0
    for line in other.split(b"\n"):
        if not depth and not start.match(line):
            rest.append(line)
            continue
        if not depth:
            blocks.append((len(rest), []))
        blocks[-1][1].append(line)
        depth += bool(OPEN.match(line)) - bool(CLOSE.match(line))
    lines = text.split(b"\n")
    bare = [[line.strip() for line in part] for part in (rest, lines)]
    place = {match.a + i: match.b + i for match in difflib.SequenceMatcher(None, *bare, autojunk=False).get_matching_blocks()
             for i in range(match.size)}
    for front, block in reversed(blocks):
        at = place[next(i for i in range(front - 1, -1, -1) if i in place and bare[0][i])] + 1
        lines[at:at] = block
    return b"\n".join(lines)


def fetch(row: dict, folder: Path) -> None:
    for part in row["parts"]:
        target, blocks = folder / part["into"], part.get("blocks", {"names": []})
        for name, data in files_of(part).items():
            path = target / name
            if name in blocks["names"]:
                data = with_blocks(path.read_bytes(), data, blocks["name"])
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    for name, line in row.get("without", []):
        lines = (folder / name).read_bytes().split(b"\n")
        kept = [text for text in lines if line.encode() not in text]
        if len(lines) - len(kept) != 1:
            raise SystemExit(f"[headers] {name} has {len(lines) - len(kept)} lines with `{line}`, and not one")
        (folder / name).write_bytes(b"\n".join(kept))


def stage(row: dict, target: Path, given: Path | None = None) -> None:
    """Have the headers in `target`: those that are there, else the ones of a folder, else from their repositories."""
    if given is None and digest(target) == row["sha256"]:
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as name:
        fresh = Path(name) / "headers"
        if given is None:
            print(f"[headers] fetching the {row['name']}", flush=True)
            fetch(row, fresh)
        else:
            shutil.copytree(given, fresh)
        if (found := digest(fresh)) != row["sha256"]:
            raise SystemExit(f"[headers] these are not the {row['name']}: digest {found}")
        shutil.rmtree(target, ignore_errors=True)
        fresh.rename(target)
