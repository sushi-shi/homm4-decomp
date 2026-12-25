"""homm4.build.debug_constants - which real numbers the source of 2002 had.

Visual C++ puts each real number of a source into .rdata under a name made of its size and value, and the linker keeps the first copy:

    x / 200.0f      __real@4@4006c800000000000000      in 2002's map under the first object of the link that needs 200.0f

So a number that the map lacks stood in no source of 2002, and one whose first object comes later stood in none of the units in front of
it. The release does not show that, because the optimizer divides by multiplying, and the size of the debug build does not either:

    source                 debug build                 release
    x / 200.0f             fdiv [200.0f]               fmul [0.005f]
    x * 0.005f             fmul [0.005f]               fmul [0.005f]
    x * 1500.0f * 0.9f     two fmul, 6 bytes each      fmul [1350.0f]
    x + y * 0.012          fmul [0.012], fadd          fmul [-0.012], fsub

A number that only fills a local variable or a static one has no such name: `float const k = 0.1f;`, `double const k_scale = 0.1;`.
"""
from __future__ import annotations

import re
import struct
from collections.abc import Iterable
from functools import cache
from itertools import combinations_with_replacement
from typing import NamedTuple

REAL = re.compile(r"__real@([48])@(\w{4})(\w{16})$")
#: More forms than this say nothing: with a hundred numbers many products meet by chance.
MOST = 4


class Real(NamedTuple):
    size: int
    value: float        # as the name has it: a float that was computed from doubles keeps their digits

    def text(self) -> str:
        """As a source writes it."""
        digits = next(text for places in range(1, 18) if self.same(float(text := f"{self.value:.{places}g}")))
        if "e+" in digits and self.value < 1e9:
            digits = f"{float(digits):.0f}"
        return f"{digits}{'' if re.search(r'[.e]', digits) else '.0'}{'f' * (self.size == 4)}"

    def same(self, value: float) -> bool:
        return self.value == value if self.size == 8 else single(self.value) == single(value)


def single(value: float) -> float:
    return struct.unpack("<f", struct.pack("<f", value))[0] if abs(value) < 3.4028235677973366e38 else value


@cache
def real(name: str) -> Real | None:
    """The number of a name: sign and exponent, then 64 bits with the leading one, as the 80 bits of the processor have them."""
    if (match := REAL.match(name)) is None:
        return None
    exponent, fraction = int(match[2], 16), int(match[3], 16)
    sign = -1 if exponent & 0x8000 else 1
    return Real(int(match[1]), sign * fraction * 2.0 ** ((exponent & 0x7fff) - 16383 - 63) if fraction else 0.0)


def forms(name: str, known: Iterable[str]) -> list[str]:
    """What gives this number in the release and needs only numbers that 2002 has at this place: the likely texts."""
    wanted = real(name)
    have = sorted({found for other in known if (found := real(other)) and found.value}, key=lambda one: (one.size != wanted.size, abs(one.value)))
    if not wanted.value:
        return []
    found = [f"{one.text()}, the same number of another type or computed" for one in have if one.same(wanted.value)]
    for one in have:
        if one.size > wanted.size:
            continue                        # a double makes the whole expression a double
        if wanted.same(1 / one.value):
            found.append(f"/ {one.text()}")
        elif wanted.same(-1 / one.value):
            found.append(f"/ {one.text()} with the other sign")
        elif wanted.same(-one.value):
            found.append(f"{one.text()} with the other sign")
    if not found:
        whole = [one for one in have if one.size == wanted.size and one.value != 1]
        found = [f"* {a.text()} * {b.text()}" for a, b in combinations_with_replacement(whole, 2) if wanted.same(a.value * b.value)]
        found += [f"* {a.text()} / {b.text()}" for a in whole for b in whole if a != b and wanted.same(a.value / b.value)]
    return list(dict.fromkeys(found)) if len(found) <= MOST else []
