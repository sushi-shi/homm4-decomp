"""homm4.core.wine - the only module that starts a Wine program.

Rules, each paid for in homm3-decomp:
- output goes to a file: wineserver inherits a pipe and keeps it open for good;
- the program has its own process group and a time limit;
- wineserver leaves after 600 idle seconds (a bare -p never leaves); a new one costs seconds;
- a new wineserver starts the services of the prefix for its first program. That
  one must not have a frozen clock, or the services wait forever;
- every program runs in UTC: LINK's time() converts through the server's zone;
- under load Wine sometimes loses a run without a word: success without the
  file, or failure without text. Only such a run is repeated;
- LINK sorts with the qsort of its C runtime, so it runs on Microsoft's MSVCRT.DLL (`native`);
  the compilers keep Wine's own;
- no window, no sound: the machine is somebody's desktop.
"""
from __future__ import annotations

import fcntl
import filecmp
import os
import re
import shutil
import signal
import subprocess
import tempfile
from datetime import datetime, timezone
from functools import cache
from pathlib import Path

from homm4.core import image
from homm4.core.project import ROOT, SPEC, directx, fetched_includes, find_ci, includes, toolchain

PREFIX = ROOT / "build/wineprefix"
#: The folder on drive C: that the game was compiled in, and the two folders of ours that it was: the original
#: headers stood beside the sources (docs/matching/README.md, "The folder of the headers").
#: Another image has a folder of its own there, with its own sources beside those that it shares with the game.
GAME = image.pin().get("folder", "Work/game")
GAME_FOLDERS = (ROOT / "src/game", ROOT / "include/game") + (() if image.IS_GAME else tuple(
    folder for top in ("src", "include") if (folder := ROOT / top / image.pin()["sources"]).is_dir()))
#: Name of a file of the game -> the one that the compiler sees in its place, for a trial: homm4.sema.forms.
INSTEAD: dict[str, str] = {}
#: The C runtime of the 32-bit programs in the prefix.
RUNTIME = PREFIX / "drive_c/windows/syswow64/msvcrt.dll"
SILENT = {
    "DISPLAY": "",
    "WAYLAND_DISPLAY": "",
    "WINEDEBUG": "fixme-all,err-kerberos",
    "WINEDLLOVERRIDES": "mscoree,mshtml,winemenubuilder.exe=d;winealsa.drv,winepulse.drv,wineoss.drv=d",
}
#: What Wine itself prints around a program's own output.
NOISE = re.compile(r"libEGL warning:|pci id for fd|MESA-LOADER:|wine:|(?:[0-9a-f]{4}:)?(?:err|fixme|warn):")


class WineError(RuntimeError):
    """A program that Wine could not start, lost three times, or had to stop."""


def windows(path: Path) -> str:
    """The Z: spelling of a Linux path, without asking `winepath` (a Wine run each)."""
    return "Z:" + str(path).replace("/", "\\")


@cache
def links() -> dict[str, Path]:
    """Folder on drive C: -> what `homm4 init` links there. The compiler sees only
    these names and `GAME`: the length of every path it is given moves its heap, and
    with it the order of the functions it writes."""
    table = {"Work/include": ROOT / "include", "Work/vendor": ROOT / "vendor", "mssdk/include": directx() / "include"}
    for compiler in SPEC["toolchain"]["compilers"]:
        home = "Program Files/Microsoft Visual Studio" if compiler == SPEC["toolchain"]["default"] else compiler
        table[f"{home}/VC98/Include"] = toolchain(compiler) / "include"
        if (mfc := toolchain(compiler) / "mfc/INCLUDE").is_dir():
            table[f"{home}/VC98/MFC/Include"] = mfc
    return table | fetched_includes()


def link() -> None:
    """Make the links of `links` in the prefix; one that is right is never touched."""
    for name, place in links().items():
        at = PREFIX / "drive_c" / name
        at.parent.mkdir(parents=True, exist_ok=True)
        if not (at.is_symlink() and at.readlink() == place):
            at.unlink(missing_ok=True)
            at.symlink_to(place)


def places() -> list[tuple[str, Path]]:
    """(folder on drive C:, folder of ours) of everything the compiler sees. `GAME` stands there twice."""
    return [*((GAME, folder) for folder in GAME_FOLDERS), *links().items()]


def gather() -> None:
    """Bring `GAME` up to date: a folder with a link to each source and each header of the game. Several compiles use it at
    once, so one at a time looks at our folders and changes only what differs; a link that is right is never touched."""
    folder = PREFIX / "drive_c" / GAME
    with (PREFIX / f"{Path(GAME).name}.lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if not image.IS_GAME:           # a prefix from before the image had folders of its own
            link()
        wanted: dict[str, str] = {}
        for ours in GAME_FOLDERS:
            own = not image.IS_GAME and image.pin()["sources"] == ours.name
            for name in os.listdir(ours):
                # Two programs may have a source or header of one name; the image compiles its own. A unit that it shares
                # with the game cannot be meant: units.<image>.toml would name both sources for one object.
                if name in wanted and not own and os.path.lexists(wanted[name]):     # not one that moves just now
                    raise SystemExit(f"[wine] C:\\Work\\game can hold only one {name}: {wanted[name]} and {ours / name}")
                wanted[name] = f"{ours}/{name}"
        wanted |= INSTEAD
        if folder.is_symlink():     # a prefix from the time when it was a link to src/game
            folder.unlink()
        folder.mkdir(parents=True, exist_ok=True)
        there = {name: os.readlink(f"{folder}/{name}") for name in os.listdir(folder)}
        for name in there.keys() - wanted.keys():
            (folder / name).unlink()
        for name, target in wanted.items():
            if there.get(name) != target:
                fresh = folder / ".new"
                fresh.unlink(missing_ok=True)
                fresh.symlink_to(target)
                fresh.replace(folder / name)


def drive(path: Path) -> str:
    """The C: name of a file or folder below one of the places."""
    for name, place in places():
        if path.is_relative_to(place):
            return "\\".join(["C:", *name.split("/"), *path.relative_to(place).parts])
    raise SystemExit(f"[wine] {path} has no name on drive C:")


def environment(clock: int | None = None, **extra: str) -> dict[str, str]:
    env = {**os.environ, **SILENT, "WINEPREFIX": str(PREFIX), "TZ": "UTC", **extra}
    if clock is not None:
        env |= {"LD_PRELOAD": os.environ["HOMM4_FAKETIME_LIB"],
                "FAKETIME": datetime.fromtimestamp(clock, timezone.utc).strftime("%Y-%m-%d %H:%M:%S"),
                "FAKETIME_DONT_FAKE_MONOTONIC": "1", "NO_FAKE_STAT": "1"}
    return env


def server(option: str) -> int:
    """`-p600` before a compile, `-k` to stop. 2: one is running already."""
    return subprocess.run(["wineserver", option], env=environment(), check=False, stdin=subprocess.DEVNULL,
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode


def boot() -> None:
    """Have a wineserver with its services; parallel compiles wait for the first of them."""
    with (PREFIX / "boot.lock").open("w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if server("-p600") != 2:
            _once(["wine", "cmd", "/c", "exit"], ROOT, environment(), 120)


def install_runtime() -> dict[str, str]:
    """Put Microsoft's MSVCRT.DLL into the prefix; the environment in which a program loads it. All others load Wine's own.
    The file is replaced and never written: `homm4 worktree` links it between the checkouts."""
    name, = SPEC["toolchain"]["linker_runtime"]["files"]
    native = Path(os.environ["HOMM4_TOOLCHAINS"]) / name
    if not filecmp.cmp(native, RUNTIME, shallow=False):
        server("-k")                # it opens the file when it starts
        new = RUNTIME.with_name(".msvcrt.new")
        shutil.copyfile(native, new)
        new.replace(RUNTIME)
    # `b` is for the 64-bit program that starts ours.
    return {"WINEDLLOVERRIDES": SILENT["WINEDLLOVERRIDES"] + ";msvcrt=n,b"}


def run(program: list[str], *, cwd: Path, outputs: list[Path] = (), clock: int | None = None,
        limit: float = 300, native: bool = False, **extra: str) -> tuple[int, str]:
    """Run `wine PROGRAM`; its exit code and text. Success means every output exists."""
    if native:
        extra |= install_runtime()
    boot()
    for _attempt in range(3):
        code, text = _once(["wine", *program], cwd, environment(clock, **extra), limit)
        written = all(path.is_file() and path.stat().st_size for path in outputs)
        said = [line for line in text.splitlines() if line.strip() and not NOISE.match(line)]
        if (code == 0 and written) or (code != 0 and said):
            return code, "\n".join(said)
    raise WineError(f"{program[0]} was lost three times (exit {code}, "
                    f"{'output' if written else 'no output'}); Wine said:\n{text[-2000:]}")


def tool(name: str, arguments: list[str], output: Path, clock: int | None = None) -> None:
    """Run a program of the default Visual C++ that writes `output`, in the folder of `output`."""
    tree = toolchain(SPEC["toolchain"]["default"])
    output.unlink(missing_ok=True)
    code, text = run([str(find_ci(tree / "bin", name)), "/nologo", *arguments], cwd=output.parent, outputs=[output], clock=clock,
                     INCLUDE=";".join(map(windows, [*includes(), directx() / "include", tree / "include"])), LIB=";".join(map(windows, [directx() / "lib", tree / "lib"])))
    if code:
        raise SystemExit(f"[{name}] {output.name}:\n{text}")


def _once(command: list[str], cwd: Path, env: dict[str, str], limit: float) -> tuple[int, str]:
    with tempfile.TemporaryFile() as log:
        try:
            process = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                                       stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
        except FileNotFoundError:
            raise WineError("no wine on PATH: run inside `nix develop .#build`") from None
        try:
            code = process.wait(timeout=limit)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
            raise WineError(f"{command[1]} ran longer than {limit:g} s") from None
        log.seek(0)
        return code, log.read().decode("latin-1")
