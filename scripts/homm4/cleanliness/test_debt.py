"""The editor reads its own files once, with the shared declarations that give their expressions a type."""
from __future__ import annotations

import hashlib
import io
import unittest
from collections import defaultdict
from contextlib import redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from homm4.cleanliness import debt, defaults, levers, scan
from homm4.compile import cc
from homm4.core import image, project


class EditorDebt(unittest.TestCase):
    def setUp(self):
        root = Path(self.enterContext(TemporaryDirectory()))
        src, inc, game = (root / path for path in ("src/campaign_editor", "include/campaign_editor", "include/game"))
        for folder in src, inc, game:
            folder.mkdir(parents=True)
        self.cpp = src / "page.cpp"
        self.cpp.write_text('#include "page.h"\n')
        (src / "stdafx.cpp").write_text('#include "page.h"\n')
        (inc / "page.h").write_text('#include "resource.h"\n#include "colors.h"\n')
        (src / "resource.h").write_text("#define IDC_RED 1001\n")
        self.shared = game / "colors.h"
        self.shared.write_text("enum color { red, green };\n")
        (root / "src/game").mkdir()
        (root / "src/game/colors.cpp").write_text('#include "colors.h"\n')
        units = {"extra": "stdafx.cpp", "page": "page.cpp", "stdafx": "stdafx.cpp"}
        sources = {unit: project.Source(unit, src / name, (), (), "") for unit, name in units.items()}
        sources["colors"] = project.Source("colors", root / "src/game/colors.cpp", (), (), "")
        for module in scan, cc, debt, levers, scan.clang:
            self.enterContext(patch.object(module, "ROOT", root))
        self.enterContext(patch.multiple(image, IS_GAME=False, KEY="editor"))
        self.enterContext(patch.object(debt, "COMMAND", "homm4 --image editor debt"))
        self.enterContext(patch.object(scan, "FOLDERS", (src, inc)))
        self.enterContext(patch.object(scan, "sources", return_value=sources))
        self.enterContext(patch.object(cc, "includes", return_value=[inc, src, game, root / "include"]))
        self.enterContext(patch.multiple(scan.clang, includes=cc.includes, toolchain=lambda _: root / "vc",
                                         directx=lambda: root / "sdk", toolchain_includes=lambda _: []))
        self.enterContext(patch.object(debt, "READ", root / image.path("config/reviews/files.tsv")))
        self.enterContext(patch.object(debt, "REVIEWS", root / image.path("config/reviews/debt.tsv")))
        self.enterContext(patch.object(debt, "PAGE", root / image.path("docs/todos/reconstruction_debt.md")))
        self.enterContext(patch.object(levers, "PAGE", root / image.path("docs/cleanup/levers.md")))
        for function in (scan.texts, scan.units, scan.included, scan.closure, scan.owners, scan.dependencies,
                         scan.programs, levers.flags, cc.entries):
            function.cache_clear()
            self.addCleanup(function.cache_clear)

    def test_one_owner_per_source_and_header_even_for_repeated_objects(self):
        self.assertEqual(set(scan.units()), {"stdafx", "page"})
        paths = [path for files in scan.owners().values() for path in files]
        self.assertCountEqual(paths, scan.texts())
        self.assertEqual({path.name for path in paths}, {"stdafx.cpp", "page.cpp", "page.h", "resource.h"})
        self.assertIn(self.shared, scan.dependencies(self.cpp))
        first = scan.key("page")
        self.shared.write_text("typedef int color;\n")
        scan.dependencies.cache_clear()
        self.assertNotEqual(first, scan.key("page"))

    def test_only_reached_editor_headers_change_the_key(self):
        def key():
            # Each command reads the directories and the dependencies again.
            for function in scan.texts, scan.included, scan.closure, scan.owners, scan.dependencies, scan.programs, cc.entries:
                function.cache_clear()
            return scan.key("page")

        source, include = scan.FOLDERS
        fallback = include.parent / "fallback.h"
        fallback.write_text("int fallback;\n")
        self.shared.write_text('#include "fallback.h"\n')
        before = key()
        self.assertIn(fallback, scan.dependencies(self.cpp))
        fallback.write_text("long fallback;\n")
        self.assertNotEqual(key(), before)
        first = key()
        (include / "other.h").write_text("int other;\n")
        self.assertEqual(key(), first)
        (source / "resource.h").write_text("#define IDC_RED 1002\n")
        resource = key()
        self.assertNotEqual(resource, first)
        # A local declaration shadows the shared one, even when both files have the same bytes.
        (include / "colors.h").write_bytes(self.shared.read_bytes())
        local = key()
        self.assertNotEqual(local, resource)
        self.shared.write_text("enum color { blue };\n")
        self.assertEqual(key(), local)
        (include / "colors.h").write_text("enum color { blue };\n")
        self.assertNotEqual(key(), local)

    def test_defaults_of_shared_declarations_are_removed_only_at_editor_calls(self):
        self.shared.write_text("void draw(int x, int depth = 1);\n")
        self.cpp.write_text('#include "page.h"\nvoid f() { draw(3, 1); }\n')
        with patch.object(defaults.clang, "arguments", return_value=["-std=c++98", "-I" + str(scan.FOLDERS[1]),
                                                                    "-I" + str(self.shared.parent), "-I" + str(self.cpp.parent)]):
            found = defaults.find("page")
        self.assertEqual(list(found), [str(self.cpp)])
        self.assertEqual(defaults.without(self.cpp.read_text(), found[str(self.cpp)]), '#include "page.h"\nvoid f() { draw(3); }\n')

    def test_only_the_synthetic_message_map_owner_has_no_class_or_size(self):
        self.cpp.write_text(scan.clang.message_maps("""
struct AFX_MSGMAP_ENTRY {};
struct page { static const AFX_MSGMAP_ENTRY _messageEntries[]; };
#define BEGIN_MESSAGE_MAP(theClass, baseClass)
BEGIN_MESSAGE_MAP(page, parent)
struct metadata { struct _MessageMapOwner { int flags; }; };
"""))
        with patch.object(scan.clang, "arguments", return_value=["-std=c++98"]):
            facts = scan.facts("page")
        self.assertEqual(facts["errors"], [])
        for kind in "class", "size":
            names = {name for record, name, *_ in facts["records"] if record == kind}
            self.assertIn("page", names)
            self.assertIn("metadata::_MessageMapOwner", names)
            self.assertNotIn("page::_MessageMapOwner", names)

    def test_missing_and_changed_reviews_are_unread(self):
        relative = "src/campaign_editor/page.cpp"
        with redirect_stdout(io.StringIO()) as output:
            debt.unread()
        self.assertIn(relative, output.getvalue())
        debt.READ.parent.mkdir(parents=True)
        row = f"{relative}\t{hashlib.sha256(self.cpp.read_bytes()).hexdigest()}\n"
        debt.READ.write_text("file\tsha256\n" + row)
        with redirect_stdout(io.StringIO()) as output:
            debt.unread()
        self.assertNotIn(relative, output.getvalue())
        self.cpp.write_text("int page;\n")
        with redirect_stdout(io.StringIO()) as output:
            debt.unread()
        self.assertIn(relative, output.getvalue())
        debt.READ.write_text("file\tsha256\n" + row + row)
        with self.assertRaisesRegex(SystemExit, "two rows"):
            debt.unread()

    def test_unit_selects_its_header_and_never_asks_the_game_map(self):
        sites = defaultdict(list, {"goto": [("", "include/campaign_editor/page.h", 4, "goto finish;"),
                                           ("", "src/campaign_editor/stdafx.cpp", 3, "goto again;")]})
        with (patch.object(scan, "gather", return_value=(sites, defaultdict(list), [])),
              patch.object(debt.tsv, "read", side_effect=AssertionError("unexpected game table")),
              redirect_stdout(io.StringIO()) as output):
            self.assertEqual(debt.main(["page", "--sites", "goto"]), 0)
        self.assertIn("goto finish", output.getvalue())
        self.assertNotIn("goto again", output.getvalue())

    def test_clang_can_widen_a_literal_without_consuming_the_comma(self):
        with patch.object(scan.Scan, "text", return_value="0,"), patch.object(scan.Scan, "meaning") as meaning:
            scan.Scan.__new__(scan.Scan).integer_literal(None, [])
        meaning.assert_not_called()

    def test_editor_page_cannot_overwrite_game_counts(self):
        game = debt.ROOT / "docs/todos/reconstruction_debt.md"
        game.parent.mkdir(parents=True)
        game.write_text("game")
        with (patch.object(scan, "gather", return_value=(defaultdict(list), defaultdict(list), [])),
              redirect_stdout(io.StringIO())):
            self.assertEqual(debt.main(["--write-readme"]), 0)
        self.assertEqual(game.read_text(), "game")
        self.assertIn("homm4 --image editor debt", debt.PAGE.read_text())
        self.assertIn("config/reviews/editor/debt.tsv", debt.PAGE.read_text())
