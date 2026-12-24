"""What must never score 100: another callee, other data, another addend, a fold nobody recorded,
another function's exception handler. Runs the real objdiff.

    python3 -m unittest discover -s scripts -t scripts
"""
from __future__ import annotations

import struct
import tempfile
import unittest
from pathlib import Path

from homm4 import model
from homm4.census import eh
from homm4.compare import normalize, report
from homm4.core import coff
from homm4.core import hold
from homm4.core.pe import Section

hold.refuse("a run of the unit tests", "build the unit you work on, `homm4 build --fast UNIT`, and commit it.")

BASE = 0x400000
CALLEE, OTHER, DATA, FUNCTION = 0x2000, 0x3000, 0x9000, 0x1000


class Image:
    """A flat memory with .text in front of 0x8000 and .data behind it."""
    base = BASE

    def __init__(self):
        self.memory = bytearray(0x10000)

    def put(self, rva: int, data: bytes) -> None:
        self.memory[rva:rva + len(data)] = data

    def read(self, rva: int, size: int) -> bytes:
        return bytes(self.memory[rva:rva + size])

    def dword(self, rva: int) -> int:
        return struct.unpack_from("<I", self.memory, rva)[0]

    def in_text(self, rva: int) -> bool:
        return rva < 0x8000

    def section_at(self, rva: int) -> Section:
        return Section(".text", 0, 0x8000, 0, 0) if rva < 0x8000 else Section(".data", 0x8000, 0x8000, 0, 0)


class Object:
    """The compiler's object, built by hand."""

    def __init__(self):
        self.coff = coff.Coff()

    def section(self, name: str, data: bytes, flags: int = coff.INITIALIZED) -> int:
        self.coff.sections.append(coff.Section(name, flags, data, len(data)))
        return len(self.coff.sections)

    def symbol(self, name: str, section: int = 0, value: int = 0, type_: int = 0, storage: int = coff.EXTERNAL) -> coff.Symbol:
        self.coff.symbols.append(coff.Symbol(name, value, section, type_, storage))
        return self.coff.symbols[-1]

    def fix(self, section: int, offset: int, symbol: coff.Symbol, kind: int = coff.DIR32) -> None:
        self.coff.sections[section - 1].relocations.append(coff.Relocation(offset, symbol, kind))


def names(functions: dict[str, int], folds: dict[str, int] = {}) -> model.Names:
    result = model.Names.__new__(model.Names)
    result.addresses = functions | folds
    result.names = {rva: name for name, rva in functions.items()}
    return result


def score(ours: Object, theirs: normalize.Theirs, known: model.Names, image: Image, funclets=None, stubs=None) -> float:
    pair = normalize.Comparison(ours.coff, {FUNCTION: theirs}, known, image, funclets or {}, stubs or {}).objects()
    with tempfile.TemporaryDirectory() as folder:
        paths = [Path(folder) / side for side in ("base.obj", "target.obj")]
        for path, object_ in zip(paths, pair):
            path.write_bytes(object_.write())
        result = report.score([{"name": "unit", "base_path": str(paths[0]), "target_path": str(paths[1])}])
    return result["units"][0]["functions"][0].get("fuzzy_match_percent", 0.0)


class References(unittest.TestCase):
    """call callee ; mov eax, [data + 8] ; ret"""
    CODE = b"\xe8\0\0\0\0\xa1\x08\0\0\0\xc3"

    def compare(self, callee: str = "?callee@@YAXXZ", place: int = DATA + 8, folds: dict[str, int] = {}) -> float:
        ours = Object()
        text = ours.section(".text", self.CODE, coff.CODE)
        ours.symbol("?function@@YAXXZ", text, 0, coff.FUNCTION_TYPE)
        ours.fix(text, 1, ours.symbol(callee), coff.REL32)
        ours.fix(text, 6, ours.symbol("?g_data@@3PAHA"))
        theirs = normalize.Theirs(FUNCTION, self.CODE, [
            (1, coff.REL32, CALLEE, (f"fn_{BASE + CALLEE:x}", 0)), (6, coff.DIR32, place, (f"data_{BASE + place:x}", 0))])
        known = names({"?function@@YAXXZ": FUNCTION, "?callee@@YAXXZ": CALLEE, "?other@@YAXXZ": OTHER,
                       "?g_data@@3PAHA": DATA}, folds)
        return score(ours, theirs, known, Image())

    def test_equal(self):
        self.assertEqual(self.compare(), 100.0)

    def test_wrong_callee(self):
        self.assertLess(self.compare(callee="?other@@YAXXZ"), 100.0)

    def test_callee_without_an_address(self):
        self.assertLess(self.compare(callee="?unknown@@YAXXZ"), 100.0)

    def test_wrong_data(self):
        self.assertLess(self.compare(place=DATA + 0x100), 100.0)

    def test_wrong_addend(self):
        self.assertLess(self.compare(place=DATA + 12), 100.0)

    def test_recorded_fold(self):
        self.assertEqual(self.compare(callee="?folded@@YAXXZ", folds={"?folded@@YAXXZ": CALLEE}), 100.0)


class Folds(unittest.TestCase):
    """call callee ; ret: a row of folds.tsv is false when our body is not the one that was kept."""

    def findings(self, kept: bytes) -> list[str]:
        ours, image = Object(), Image()
        image.put(CALLEE, kept)
        text = ours.section(".text", b"\xe8\0\0\0\0\xc3", coff.CODE)
        ours.fix(text, 1, ours.symbol("?other@@YAXXZ"), coff.REL32)
        ours.symbol("?folded@@YAXXZ", text, 0, coff.FUNCTION_TYPE)
        known = names({"?callee@@YAXXZ": CALLEE, "?other@@YAXXZ": OTHER}, {"?folded@@YAXXZ": CALLEE})
        pair = normalize.Comparison(ours.coff, {}, known, image, {}, {})
        pair.inventory()
        return [kind for kind, *_ in pair.findings]

    def test_equal_but_for_the_reference(self):
        self.assertEqual(self.findings(b"\xe8\x12\x34\0\0\xc3"), ["extra"])

    def test_other_instructions(self):
        self.assertEqual(self.findings(b"\xe9\x12\x34\0\0\xc3"), ["fold", "extra"])


class Recursion(unittest.TestCase):
    """call function ; ret: the delinked object has no relocation for a call of itself."""

    def test_call_of_itself(self):
        ours = Object()
        text = ours.section(".text", b"\xe8\0\0\0\0\xc3", coff.CODE)
        ours.fix(text, 1, ours.symbol("?function@@YAXXZ", text, 0, coff.FUNCTION_TYPE), coff.REL32)
        theirs = normalize.Theirs(FUNCTION, b"\xe8\xfb\xff\xff\xff\xc3", [])
        self.assertEqual(score(ours, theirs, names({"?function@@YAXXZ": FUNCTION}), Image()), 100.0)


class Constants(unittest.TestCase):
    """push offset "text" ; ret"""

    def compare(self, ours_text: bytes, retail_text: bytes) -> float:
        ours, image, code = Object(), Image(), b"\x68\0\0\0\0\xc3"
        text, data = ours.section(".text", code, coff.CODE), ours.section(".data", ours_text)
        ours.symbol("?function@@YAXXZ", text, 0, coff.FUNCTION_TYPE)
        ours.fix(text, 1, ours.symbol("??_C@_04ABCD@text?$AA@", data))
        image.put(DATA, retail_text)
        theirs = normalize.Theirs(FUNCTION, code, [(1, coff.DIR32, DATA, (f"data_{BASE + DATA:x}", 0))])
        return score(ours, theirs, names({"?function@@YAXXZ": FUNCTION}), image)

    def test_same_bytes(self):
        self.assertEqual(self.compare(b"text\0", b"text\0"), 100.0)

    def test_other_bytes(self):
        self.assertLess(self.compare(b"text\0", b"test\0"), 100.0)

    def test_zeros_prove_nothing(self):
        self.assertLess(self.compare(b"\0", b"\0"), 100.0)


class Handlers(unittest.TestCase):
    """push offset handler ; ret, with one state whose funclet destroys an object"""
    STUB, FUNCLET, INFO, UNWIND, DESTRUCTOR = 0x7010, 0x7000, 0xA000, 0xA020, 0x2100

    def compare(self, destructor: str = "??1t_a@@QAE@XZ", next_state: int = -1) -> float:
        ours, image, code = Object(), Image(), b"\x68\0\0\0\0\xc3"
        funclet = b"\x8d\x4d\xf0\xe9\0\0\0\0"
        text = ours.section(".text", code, coff.CODE)
        band = ours.section(".text$x", funclet + b"\xb8\0\0\0\0\xe9\0\0\0\0", coff.CODE)
        data = ours.section(".xdata$x", struct.pack("<8I", eh.MAGIC, 1, 0, 0, 0, 0, 0, 0) + struct.pack("<iI", next_state, 0))
        ours.symbol("?function@@YAXXZ", text, 0, coff.FUNCTION_TYPE)
        state = ours.symbol("$L1", band, 0, storage=coff.LABEL)
        handler = ours.symbol("$L2", band, len(funclet), storage=coff.LABEL)
        info, unwind = (ours.symbol(name, data, at, storage=coff.STATIC) for name, at in (("$T3", 0), ("$T4", 32)))
        ours.fix(text, 1, handler)
        ours.fix(band, 4, ours.symbol(destructor), coff.REL32)
        ours.fix(band, len(funclet) + 1, info)
        ours.fix(band, len(funclet) + 6, ours.symbol("___CxxFrameHandler"), coff.REL32)
        ours.fix(data, 8, unwind)
        ours.fix(data, 36, state)

        image.put(self.FUNCLET, funclet[:4] + struct.pack("<i", self.DESTRUCTOR - self.FUNCLET - 8))
        image.put(self.STUB, b"\xb8" + struct.pack("<I", BASE + self.INFO))
        image.put(self.INFO, struct.pack("<8I", eh.MAGIC, 1, BASE + self.UNWIND, 0, 0, 0, 0, 0))
        image.put(self.UNWIND, struct.pack("<iI", -1, BASE + self.FUNCLET))
        theirs = normalize.Theirs(FUNCTION, code, [(1, coff.DIR32, self.STUB, (f"stub_{BASE + self.STUB:x}", 0))])
        known = names({"?function@@YAXXZ": FUNCTION, "??1t_a@@QAE@XZ": self.DESTRUCTOR, "??1t_b@@QAE@XZ": OTHER})
        return score(ours, theirs, known, image, {self.FUNCLET: len(funclet)}, {FUNCTION: self.STUB})

    def test_equal(self):
        self.assertEqual(self.compare(), 100.0)

    def test_funclet_destroys_another_class(self):
        self.assertLess(self.compare(destructor="??1t_b@@QAE@XZ"), 100.0)

    def test_other_unwind_map(self):
        self.assertLess(self.compare(next_state=0), 100.0)


if __name__ == "__main__":
    unittest.main()
