"""The order in which LINK compares equal functions that lead to equal functions."""
from __future__ import annotations

import unittest
from typing import NamedTuple

from homm4.build import turns


class Function(NamedTuple):
    length: tuple[int, int]
    own: tuple
    refers: tuple


def jump(to: str) -> Function:
    return Function((5, 1), ("jmp",), ((1, "-", to),))


BODY = Function((90, 0), ("body",), ())
FUNCTIONS = {("-", name): one for name, one in
             {"f": jump("d"), "g": jump("e"), "d": jump("a"), "e": jump("b"), "a": BODY, "b": BODY}.items()}


def order(names: str) -> list[turns.Key]:
    return [("-", name) for name in names]


class Turns(unittest.TestCase):
    def test_two_rounds(self) -> None:
        self.assertEqual(set(turns.merge(order("fgdeab"), FUNCTIONS).into), {("-", "e"), ("-", "b")})
        self.assertEqual(set(turns.merge(order("defgab"), FUNCTIONS).into), {("-", "e"), ("-", "g"), ("-", "b")})

    def test_first(self) -> None:
        apart = dict(zip(order("fgdeab"), (1, 2, 3, 3, 4, 4)))
        merged = apart | {("-", "g"): 1}
        self.assertEqual(turns.first(order("fgdeab"), FUNCTIONS, apart, {}), [])
        front = turns.first(order("fgdeab"), FUNCTIONS, merged, {})
        self.assertEqual(front, order("d"))
        front = turns.first(order("defgab"), FUNCTIONS, apart, {})
        self.assertEqual(front, order("g"))

    def test_none(self) -> None:
        self.assertIsNone(turns.first(order("ab"), FUNCTIONS, dict(zip(order("ab"), (1, 2))), {}))


if __name__ == "__main__":
    unittest.main()
