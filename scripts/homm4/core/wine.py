"""homm4.core.wine - the only module that starts a Wine program.

Rules, each paid for in homm3-decomp:
- output goes to a file: wineserver inherits a pipe and keeps it open for good;
- the program has its own process group and a time limit;
- wineserver leaves after 60 idle seconds (a bare -p never leaves);
- every program runs in UTC: LINK's time() converts through the server's zone;
- under load Wine sometimes loses a run without a word: success without the
  file, or failure without text. Only such a run is repeated;
- no window, no sound: the machine is somebody's desktop.
"""
from __future__ import annotations

import os
import re
import signal
import subprocess
import tempfile
from datetime import datetime, timezone
from pathlib import Path

from homm4.core.project import ROOT

PREFIX = ROOT / "build/wineprefix"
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


def environment(clock: int | None = None, **extra: str) -> dict[str, str]:
    env = {**os.environ, **SILENT, "WINEPREFIX": str(PREFIX), "TZ": "UTC", **extra}
    if clock is not None:
        env |= {"LD_PRELOAD": os.environ["HOMM4_FAKETIME_LIB"],
                "FAKETIME": datetime.fromtimestamp(clock, timezone.utc).strftime("%Y-%m-%d %H:%M:%S"),
                "FAKETIME_DONT_FAKE_MONOTONIC": "1", "NO_FAKE_STAT": "1"}
    return env


def server(option: str) -> None:
    """`-p60` before a compile, `-k` to stop, `--wait` after setting up."""
    subprocess.run(["wineserver", option], env=environment(), check=False,
                   stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def run(program: list[str], *, cwd: Path, outputs: list[Path] = (), clock: int | None = None,
        limit: float = 300, **extra: str) -> tuple[int, str]:
    """Run `wine PROGRAM`; its exit code and text. Success means every output exists."""
    server("-p60")
    for _attempt in range(3):
        code, text = _once(["wine", *program], cwd, environment(clock, **extra), limit)
        written = all(path.is_file() and path.stat().st_size for path in outputs)
        said = [line for line in text.splitlines() if line.strip() and not NOISE.match(line)]
        if (code == 0 and written) or (code != 0 and said):
            return code, "\n".join(said)
    raise WineError(f"{program[0]} was lost three times (exit {code}, "
                    f"{'output' if written else 'no output'}); Wine said:\n{text[-2000:]}")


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
