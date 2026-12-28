"""Ordinary functions with the same bytes outside the linker's fields."""
from __future__ import annotations

import unittest
from unittest.mock import Mock

from homm4.compile.placements import Piece, Placer
from homm4.core.pe import Pe, Section


class BodyTies(unittest.TestCase):
    def setUp(self):
        self.placer = Placer.__new__(Placer)
        self.placer.pieces = {}
        self.placer.asked = {}
        self.placer.seeds = {}
        self.groups = {}

    def body(self, rva, *fields):
        key = ("unit", len(self.placer.seeds) + 1, 0)
        self.placer.asked[key, rva] = list(fields)
        self.placer.seeds[key] = (rva, "body")
        self.groups.setdefault(rva, []).append(key)
        return key

    def test_member_offsets_and_folds(self):
        reader = self.body(0x10, ("table", 0x100))
        first = self.body(0x20, ("table", 0x100))
        folded = self.body(0x20, ("table", 0x100))
        self.body(0x20, ("table", 0x110))
        self.body(0x30, ("other", 0x200), ("other", 0x210))
        consistent = self.body(0x30, ("other", 0x200), ("other", 0x200))
        self.placer.distinguish(self.groups)
        self.assertEqual(set(self.placer.seeds), {reader, first, folded, consistent})

    def test_no_agreement_keeps_the_candidates(self):
        self.body(0x10, ("table", 0x100))
        self.body(0x20, ("table", 0x110))
        self.body(0x20, ("table", 0x120))
        self.placer.distinguish(self.groups)
        self.assertEqual(len(self.placer.seeds), 3)

    def test_local_constant_tables(self):
        self.placer.view = Mock(spec=Pe)
        self.placer.view.section_at.return_value = Section(".rdata", 0x100, 8, 0, 8)
        self.placer.view.read.return_value = b"abcdefgh"
        for index, content in enumerate((b"abcdefgh", b"ijklmnop"), 4):
            table = ("unit", index, 0)
            self.placer.pieces[table] = Piece(".rdata", False, content, (), ())
            self.body(0x10, (table, 0x100))
        self.placer.distinguish(self.groups)
        self.assertEqual(list(self.placer.seeds), [self.groups[0x10][0]])
