"""The Windows editor link must move library references without moving constants."""
from __future__ import annotations

import hashlib
import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import Mock, patch

from homm4.build import stingray
from homm4.core import coff, image, resources


class LibraryInput(unittest.TestCase):
    def test_wrong_version_fails_before_extraction(self):
        with TemporaryDirectory() as work:
            exe = Path(work) / "campaign_editor.exe"
            exe.write_bytes(b"other")
            pin = dict(path=str(exe), size=5, sha256=hashlib.sha256(b"right").hexdigest())
            with patch.object(image, "KEY", "editor"), patch.object(image, "pin", return_value=pin), \
                    patch.object(stingray, "Pe") as parse:
                with self.assertRaisesRegex(SystemExit, "pinned"):
                    stingray.original()
                parse.assert_not_called()

    def test_cross_section_call_interior_address_and_folded_overrides(self):
        # The local call goes to byte 15 in the same section. The second
        # calls a function in a different section. Two other slots share
        # definitions outside the input. Each alias takes two symbol records.
        code = b"\xe8\x0a\0\0\0\xe8\xf6\x0f\0\0\xa1\x10\x30\x40\0\xc3"
        program = Mock()
        program.read.side_effect = lambda r, n: {0x1000: code, 0x2000: b"\xc3"}[r][:n]
        spans = [stingray.Part("toolkit", ".text", 0x1000, 0x1010, 1),
                 stingray.Part("foundation", ".text", 0x2000, 0x2001, 16)]
        fixups = list(stingray.transfers(program, [(0x1000, 16)]))
        self.assertEqual(fixups, [(0x1001, 0x100F, coff.REL32), (0x1006, 0x2000, coff.REL32)])
        fixups.append((0x100B, 0x3010, coff.DIR32))
        define = {0x1000: {"first"}, 0x4000: {"one"}, 0x4010: {"two"}}
        outside = {0x3010: ("object", 16), 0x4000: ("fold_a", 0), 0x4010: ("fold_b", 0)}
        with patch.object(stingray, "parts", return_value=spans), patch.object(stingray.tables, "functions", return_value=[]), \
                patch.object(stingray, "fields", return_value=fixups), patch.object(stingray, "callers", return_value=(set(), set())), \
                patch.object(stingray, "bindings", return_value=(define, outside)), patch.object(stingray.tsv, "read", return_value=[]), \
                patch.object(stingray.rtti, "Types", return_value=Mock(tables={})):
            files = stingray.make(program)
        toolkit = coff.Coff.parse(files["toolkit.lib"][0].write(), "toolkit.obj")
        foundation = coff.Coff.parse(files["foundation.lib"][0].write(), "foundation.obj")
        first, = toolkit.sections
        second, = foundation.sections
        self.assertEqual(sum(map(len, files.values())), stingray.OBJECTS)
        self.assertEqual(second.align, 16)
        self.assertEqual(first.data, code[:6] + bytes(4) + b"\xa1\x10\0\0\0\xc3")
        self.assertEqual([(r.offset, r.kind, r.symbol.section) for r in first.relocations],
                         [(6, coff.REL32, 0), (11, coff.DIR32, 0)])
        self.assertEqual(first.relocations[0].symbol.storage, coff.EXTERNAL)
        mark, other = foundation.symbols
        self.assertEqual((mark.name, mark.value), (coff.COMPILER, 11 << 16 | 8447))
        self.assertEqual((other.name, other.section, other.storage), (first.relocations[0].symbol.name, 1, coff.EXTERNAL))
        self.assertEqual(first.relocations[1].symbol.name, "object")
        targets, index, weak = {}, 0, {}
        for symbol in toolkit.symbols:
            targets[index] = symbol.name
            index += 1 + len(symbol.aux) // 18
            if symbol.storage == coff.WEAK:
                to, alias = struct.unpack_from("<II", symbol.aux)
                self.assertEqual(alias, coff.ALIAS)
                weak[symbol.name] = targets[to]
        self.assertEqual(weak, {"one": "fold_a", "two": "fold_b"})

    def test_names_stand_in_the_order_of_the_compiler(self):
        # A function names a virtual table with two slots, then two others:
        # the slots from the last to the first, then the rest from the last to the first.
        spans = [stingray.Part("toolkit", ".text", 0x1000, 0x1010, 1), stingray.Part("toolkit", ".rdata", 0x2000, 0x2008, 4)]
        fixups = [(at, to, coff.DIR32) for at, to in [(0x1001, 0x2000), (0x1006, 0x3020), (0x100B, 0x3030), (0x2000, 0x3000), (0x2004, 0x3010)]]
        with patch.object(stingray.tables, "functions", return_value=[Mock(rva=0x1000, size=16)]), \
                patch.object(stingray.rtti, "Types", return_value=Mock(tables={0x2000: None})):
            order = [to for _, to, function in stingray.mentions(Mock(), spans, fixups) if function]
        self.assertEqual(order, [0x2000, 0x3010, 0x3000, 0x3030, 0x3020])

    def test_indexed_bitmap_keeps_the_complete_dib_and_its_palette(self):
        for bits, explicit in [(1, 0), (4, 3), (8, 0)]:
            colors = explicit or 1 << bits
            dib = struct.pack("<IiiHHIIiiII", 40, 1, 1, 1, bits, 0, 4, 0, 0, explicit, 0) + bytes(4 * colors + 4)
            bmp = resources.bitmap_file(resources.Resource(resources.BITMAP, 1, 0, dib))
            self.assertEqual(bmp[14:], dib)
            self.assertEqual(struct.unpack_from("<2sIHHI", bmp), (b"BM", len(bmp), 0, 0, 14 + 40 + colors * 4))
        with self.assertRaises(ValueError):
            resources.bitmap_file(resources.Resource(resources.BITMAP, 1, 0, dib[:44]))
