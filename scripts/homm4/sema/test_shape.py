"""What `homm4 sema shape` must never call equal: another size, a call at another offset, a call more or less.

    python3 -m unittest discover -s scripts -t scripts
"""
from __future__ import annotations

import unittest

from homm4.core import hold, linker_map, tables
from homm4.sema import shape

hold.refuse("a run of the unit tests", "build the unit you work on, `homm4 build --fast UNIT`, and commit it.")


class Verdicts(unittest.TestCase):
    def test_only_the_same_shape_is_equal(self):
        # abbreviate_number, then its initializers up to the padding, then the first inline function.
        first, _, _, _, last, inline, *_ = tables.shapes()
        self.assertEqual([one.sizes for one in (first, last, inline)],
                         [range(0x478, 0x479), range(0x19, 0x29), range(0x31, 0x41)])
        for debug in (first, last, inline):
            calls = tuple((at, "f") for at in debug.calls)
            moved = (*calls[:-1], (calls[-1][0] + 1, "f"))
            for size, ours, verdict in ((debug.sizes[0], calls, shape.EQUAL), (debug.sizes[-1], calls, shape.EQUAL),
                                        (debug.sizes[0] - 1, calls, shape.SIZE), (debug.sizes[-1] + 1, calls, shape.SIZE),
                                        (debug.sizes[0], moved, shape.CALLS), (debug.sizes[0], calls[:-1], shape.CALLS)):
                self.assertEqual(shape.Row("u", shape.Compiled("f", debug.kind, size, ours), debug).verdict, verdict)

    def test_fixups_run_backwards_too(self):
        self.assertEqual(linker_map.relative_fixups("FIXUPS: 2000 10 fffffff0 fffffe34\n text\nFIXUPS: 1000 5\n"),
                         [0x1000, 0x1005, 0x1E34, 0x2000, 0x2010])


if __name__ == "__main__":
    unittest.main()
