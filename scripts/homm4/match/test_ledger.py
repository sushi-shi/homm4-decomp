"""The ledger's rules: damage to it would be permanent and quiet."""
from __future__ import annotations

import unittest

from homm4.core import hold
from homm4.match.ledger import Row, update_rows

hold.refuse("a run of the unit tests", "build the unit you work on, `homm4 build --fast UNIT`, and commit it.")


def after(score: float | None, text: str, old: Row | None) -> Row:
    current = {} if score is None else {0x1000: ("unit", "?new@@YAXXZ", score, text)}
    return update_rows(current, {} if old is None else {0x1000: old})[0x1000]


class Update(unittest.TestCase):
    OLD = Row("unit", "?old@@YAXXZ", 90.0, 95.0, "tokens1:a")

    def scores(self, row: Row) -> tuple:
        return row.cur, row.max

    def test_first_score(self):
        self.assertEqual(self.scores(after(70.0, "tokens1:a", None)), (70.0, 70.0))

    def test_max_is_held_while_the_text_is_the_same(self):
        self.assertEqual(self.scores(after(80.0, "tokens1:a", self.OLD)), (80.0, 95.0))

    def test_an_edit_starts_max_again(self):
        self.assertEqual(self.scores(after(80.0, "tokens1:b", self.OLD)), (80.0, 80.0))

    def test_a_new_peak_raises_both(self):
        self.assertEqual(self.scores(after(100.0, "tokens1:b", self.OLD)), (100.0, 100.0))

    def test_an_unknown_text_proves_no_edit(self):
        row = after(80.0, "-", self.OLD)
        self.assertEqual((self.scores(row), row.src_hash), ((80.0, 95.0), "tokens1:a"))

    def test_a_new_name_keeps_the_row(self):
        self.assertEqual(after(90.0, "tokens1:a", self.OLD).name, "?new@@YAXXZ")

    def test_a_vanished_function_keeps_its_peak(self):
        self.assertEqual(self.scores(after(None, "-", self.OLD)), (None, 95.0))

    def test_cur_above_max_is_refused(self):
        with self.assertRaises(ValueError):
            Row("unit", "f", 90.0, 80.0, "-")


if __name__ == "__main__":
    unittest.main()
