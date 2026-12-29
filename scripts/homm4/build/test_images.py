"""Choosing a target must not compile, score or overwrite the other target by accident."""
from __future__ import annotations

import hashlib
import io
import os
import struct
import subprocess
import sys
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

from homm4.build import build, chosen, exact, in_order
from homm4.core import coff, image, pe, project, tables
from homm4.init import toolchain
from homm4.match import page


class Images(unittest.TestCase):
    def setUp(self):
        self.root = Path(self.enterContext(TemporaryDirectory()))
        self.enterContext(redirect_stdout(io.StringIO()))
        self.enterContext(redirect_stderr(io.StringIO()))
        self.enterContext(patch.dict(os.environ, {}, clear=True))
        self.enterContext(patch.object(build, "ROOT", self.root))
        self.enterContext(patch.object(toolchain, "ROOT", self.root))
        self.enterContext(patch.object(image, "KEY", "game"))
        self.enterContext(patch.object(image, "IS_GAME", True))
        self.enterContext(patch.object(image, "pins", return_value={
            key: dict(name=key, path=f"build/orig/{key}.exe", env=f"TEST_{key}", option=f"--{key}-exe",
                      optional=key != "game", size=len(key), sha256=hashlib.sha256(key.encode()).hexdigest())
            for key in ("game", "editor")
        }))
        for key, pin in image.pins().items():
            path = self.root / key
            path.write_bytes(key.encode())
            os.environ[pin["env"]] = str(path)

    def test_claim_comment_fix_edits_only_the_chosen_sources(self):
        other = self.root / "src/game/shared.cpp"
        editor = self.root / "include/campaign_editor/page.h"
        bad = "VA(0x00401000, 0x10)\n// Draw the page.\nvoid draw();\n"
        for path in (other, editor):
            path.parent.mkdir(parents=True)
            path.write_text(bad)
        image.pins()["editor"]["sources"] = "campaign_editor"
        image.select(["--image", "editor"])
        with patch.object(build.claim_comments, "ROOT", self.root):
            self.assertEqual(build.claim_comments.main(["--fix"]), 0)
        self.assertTrue(editor.read_text().startswith("// Draw the page."))
        self.assertEqual(other.read_text(), bad)

    def test_explicit_image_overrides_environment_and_owns_its_build(self):
        os.environ[image.ENV] = "game"
        self.assertEqual(image.select(["--image=editor", "init"]), ["init"])
        self.assertEqual(os.environ[image.ENV], "editor")
        self.assertEqual(image.path("config/units.toml"), "config/units.editor.toml")
        self.assertEqual(image.path("config/match_baseline.tsv"), "config/match_baseline.editor.tsv")
        self.assertEqual(image.path("config/reviews/files.tsv"), "config/reviews/editor/files.tsv")
        self.assertEqual(image.path("docs/todos/reconstruction_debt.md"), "docs/todos/reconstruction_debt.editor.md")
        self.assertEqual(image.path("docs/cleanup/levers.md"), "docs/cleanup/levers.editor.md")
        self.assertEqual(image.path("docs/todos/order-of-sections.md"), "docs/todos/order-of-sections.editor.md")
        self.assertEqual(image.path("config/exact/fold.tsv"), "config/exact/editor/fold.tsv")
        self.assertEqual(image.filename(".rsp"), "editor.rsp")
        self.assertEqual(image.command(), "homm4 --image editor")
        for path in ("link", "debug", "vc6", "objdiff", "gen", "delink", "pdb"):
            self.assertEqual(image.path(f"build/{path}/a"), f"build/editor/{path}/a")
        self.assertEqual(image.path("build/orig/a"), "build/orig/a")
        self.assertEqual(image.path("build.ninja"), "build/editor/build.ninja")
        image.select(["--image", "game", "init"])
        self.assertEqual(image.path("build.ninja"), "build.ninja")
        self.assertEqual(image.path("config/retail/functions.tsv"), "config/retail/functions.tsv")
        self.assertEqual(image.path("config/reviews/debt.tsv"), "config/reviews/debt.tsv")

    def test_editor_link_reads_its_own_archives_in_the_order_of_the_default_requests(self):
        image.select(["--image", "editor"])
        sdk = self.root / "sdk"
        sdk.mkdir()
        (self.root / "editor.rsp").write_text("one.obj\nzlib.lib\nstingray.obj\n")
        def write_object(name, directive):
            data = coff.Coff([coff.Section(".drectve", 0x00100A00, directive, len(directive))]).write()
            (self.root / name).write_bytes(data)
            return data

        one = write_object("one.obj", b'/DEFAULTLIB:nafxcw.lib /DEFAULTLIB:"libcmt.lib" -defaultlib:libcpmt /DEFAULTLIB:OLDNAMES')
        request = write_object("stingray.obj", b'/DEFAULTLIB:"foundation.lib" /DEFAULTLIB:"toolkit.lib" /DEFAULTLIB:libcmt')
        for name in ("zlib.lib", "toolkit.lib", "foundation.lib", "libcmt.lib"):
            (self.root / name).touch()
        for name in ("nafxcw.lib", "LIBCMT.LIB", "libcpmt.lib", "oldnames.lib", "ctl3d32s.lib"):
            (sdk / name).touch()
        with patch.object(chosen.vendor, "places", return_value=[sdk]):
            objects, libraries = chosen.command_line(self.root)
        self.assertEqual(objects, [("one", one), ("stingray", request)])
        self.assertEqual(libraries, [self.root / "zlib.lib", sdk / "nafxcw.lib", self.root / "libcmt.lib",
                                     sdk / "libcpmt.lib", sdk / "oldnames.lib", self.root / "foundation.lib",
                                     self.root / "toolkit.lib"])
        image.select(["--image", "game"])
        self.assertEqual(image.path("config/exact/fold.tsv"), "config/exact/fold.tsv")
        self.assertEqual(image.filename(), "game.exe")
        self.assertEqual(image.command(), "homm4")

    def test_fold_candidates_include_static_copies_but_exclude_discarded_public_names(self):
        def entry(unit, name, static=False):
            return exact.Entry(unit, 1, name, static, (), ())

        first = entry("a", "kept")
        local = entry("a", "local", True)
        second = entry("b", "local", True)
        symbols = [SimpleNamespace(function=True, name=name) for name in ("kept", "local")]
        objects = [("a", [first, local, entry("a", "discarded")]), ("b", [second, entry("b", "kept")])]
        with patch.object(exact, "objects", return_value=objects), patch.object(exact, "entries", side_effect=lambda _, rows: rows):
            self.assertEqual(exact.candidates(SimpleNamespace(symbols=symbols)),
                             {("-", "kept"): first, ("a", "local"): local, ("b", "local"): second})

    def test_fold_copy_belongs_to_the_library_of_the_interval(self):
        rows = [tables.Unit(name, start, lib, "lib") for start, (name, lib) in enumerate((
            ("runtime", "libcmt"), ("libcpmt", "libcpmt"), ("ctl3d", "ctl3d"),
            ("mfc_first", "nafxcw"), ("mfc_tail", "nafxcw"), ("runtime_tail", "libcmt")))]
        with patch.object(tables, "link_order", return_value=rows), patch.object(tables, "unit_of", side_effect=lambda i: rows[i].unit):
            self.assertTrue(exact.stands_in("libcpmt/xlocale", 0))
            image.select(["--image", "editor"])
            self.assertFalse(exact.stands_in("libcpmt/xlocale", 0))
            self.assertTrue(exact.stands_in("libcpmt/xlocale", 1))
            self.assertTrue(exact.stands_in("ctl3d32s/CTL3D", 2))
            self.assertTrue(exact.stands_in("nafxcw/wincore", 3))
            self.assertTrue(exact.stands_in("nafxcw/wincore", 4))
            self.assertFalse(exact.stands_in("libcmt/frame", 4))
            self.assertTrue(exact.stands_in("libcmt/frame", 5))

    def test_neutral_oldnames_member_requests_the_runtime_symbol(self):
        alias = coff.Symbol("_chdir", 0, 0, 0, coff.WEAK, struct.pack("<II10x", 0, coff.ALIAS))
        target = coff.Symbol("__chdir", 0, 0, 0, coff.EXTERNAL)
        data = coff.Coff([coff.Section(".text", 0, b"", 0)], [target, alias]).write()
        data = b"\0\0" + data[2:]
        self.assertEqual(chosen.wanted(data), (["__chdir"], ["_chdir"]))
        with self.assertRaises(ValueError):
            coff.Coff.parse(data, "ordinary i386 input")

    def test_default_library_can_be_requested_by_another_library(self):
        first = self.root / "BASE.LIB"
        second = self.root / "more.lib"
        directive = b" /DEFAULTLIB:MORE "
        use = coff.Symbol("use", 0, 0, 0, coff.EXTERNAL)
        call = coff.Symbol("call", 0, 0, 0, coff.EXTERNAL)
        entry = coff.Coff([], [use]).write()
        code = coff.Section(".text", 0x60000020, b"\xc3", 1)
        member = coff.Coff([code, coff.Section(".drectve", 0, directive, len(directive))],
                           [coff.Symbol("use", 0, 1, 0, coff.EXTERNAL), call])
        coff.archive(first, [("one.obj", member.write())])
        coff.archive(second, [("two.obj", coff.Coff([code], [coff.Symbol("call", 0, 1, 0, coff.EXTERNAL)]).write())])
        self.assertEqual([unit for unit, _ in chosen.taken([("app", entry)], [first])], ["base/one", "more/two"])

    def test_data_gap_can_reach_past_either_neighbour_in_a_shorter_link(self):
        image_ = pe.Pe.__new__(pe.Pe)
        image_.sections = [pe.Section(".rdata", 0x1000, 4, 0, 4), pe.Section(".data", 0x2000, 8, 4, 8)]
        image_.data = b"abcdabcd1234"
        image_.base, image_.end = 0x400000, 0x2008
        data = SimpleNamespace(ours=image_, theirs=image_)

        def gap(left, right):
            before = in_order.Part(left, 0, 1, "left")
            after = in_order.Part(right, 0, 1, "right")
            return in_order.InOrder.as_ours(data, 0x2000, 0x2004, before, after, ".data")

        self.assertEqual(gap(0x2000, 0x2000), 0x2000)
        self.assertEqual(gap(0x2006, 0x2004), 0x2000)
        self.assertIsNone(gap(0x2004, 0x2000))
        self.assertIsNone(gap(0x1000, 0x2000))

    def test_interior_addresses_alone_do_not_bound_a_reordered_bss_part(self):
        subject = SimpleNamespace(ours=None, where=lambda *_: ".bss", beside=SimpleNamespace(labels=[]),
                                  parts={100: SimpleNamespace(size=16)}, back={104: {204}, 108: {308}}, moved={}, mixed={})
        in_order.InOrder.place(subject)
        self.assertEqual((subject.moved, subject.mixed), ({}, {}))
        subject.beside.labels = [104, 108]
        in_order.InOrder.place(subject)
        self.assertEqual((subject.moved, subject.mixed), ({100: 204}, {100: 316}))

    def test_library_compilers_do_not_inherit_the_editor_mfc_tree(self):
        project.toolchain_includes.cache_clear()
        self.addCleanup(project.toolchain_includes.cache_clear)
        with patch.object(project, "MANIFEST", project.ROOT / "config/units.editor.toml"):
            self.assertEqual(project.toolchain_includes("msvc6-sp5"), ["mfc/INCLUDE"])
            self.assertEqual(project.toolchain_includes("msvc6-sp3"), [])
            self.assertEqual(project.toolchain_includes("msvc5.0-rtm"), [])

    def test_scores_include_only_the_source_libraries_of_this_image(self):
        units = [tables.Unit("deflate", 16, "zlib", "name"), tables.Unit("htmlhelp", 32, "htmlhelp", "lib"),
                 tables.Unit("shi_new", 48, "haw32m", "lib"), tables.Unit("mfc", 64, "nafxcw", "lib")]
        by_address = {unit.start: unit.unit for unit in units}
        with (patch.object(tables, "link_order", return_value=units),
              patch.object(tables, "unit_of", side_effect=by_address.__getitem__),
              patch.object(tables, "functions") as functions,
              patch.object(page, "sources", return_value=set(by_address.values()) - {"mfc"})):
            functions.return_value = [tables.Function(address, 8, 8) for address in by_address]
            whole, _, compiled = page.totals({})
            self.assertEqual((whole.count, whole.bytes), (3, 24))
            self.assertEqual(set(compiled), {"deflate", "htmlhelp", "shi_new"})
            functions.return_value = [tables.Function(16, 8, 8)]
            self.assertEqual(set(page.totals({})[1]), {"zlib"})

    def test_text_shifts_use_the_selected_link_order(self):
        from homm4.build import steps

        for start in (0x4D3E70, 0x24CCF0):
            with self.subTest(start=start):
                order = [tables.Unit("main", 0x1000, "-", "name"), tables.Unit("deflate", start, "zlib", "name")]
                text = SimpleNamespace(end=start + 0x100)
                pe = SimpleNamespace(text=text, in_text=lambda at: 0x1000 <= at < text.end)
                images = SimpleNamespace(home={0x1000: "main", start + 0x10: "deflate"}, names={}, folded=set())
                mapping = SimpleNamespace(images=images, theirs=pe, ours=pe, mine=SimpleNamespace(placed=[]),
                                          place={start: start + 0x10})
                with patch.object(tables, "link_order", return_value=order), patch.object(tables, "functions", return_value=[]), \
                        patch.object(steps.tsv, "read", return_value=[]):
                    self.assertEqual(steps.Walk(mapping).library, start + 0x10)
                    mapping.place.clear()
                    self.assertEqual(steps.Walk(mapping).library, start + 0x10)

    def test_init_editor_needs_only_its_own_program(self):
        image.select(["--image", "editor"])
        del os.environ["TEST_game"]
        with patch.object(toolchain, "create_prefix"), patch.object(toolchain, "sources", return_value={}):
            toolchain.main(["--exe", str(self.root / "editor")])
        self.assertEqual((self.root / image.pin()["path"]).read_bytes(), b"editor")
        self.assertFalse((self.root / image.pins()["game"]["path"]).exists())
        with self.assertRaisesRegex(SystemExit, "sha256"):
            toolchain.stage(image.pin(), str(self.root / "game"))
        self.assertEqual((self.root / image.pin()["path"]).read_bytes(), b"editor")

    def test_missing_editor_fails_before_the_game_starts(self):
        del os.environ["TEST_editor"]
        with patch.object(subprocess, "run") as run:
            with self.assertRaisesRegex(SystemExit, "--skip-image editor"):
                build.main([])
            run.assert_not_called()
            run.return_value.returncode = 0
            self.assertEqual(build.main(["--skip-image", "editor"]), 0)
            self.assertEqual(run.call_args.args[0][-3:], ["--image", "game", "build"])
            self.assertEqual(run.call_count, 1)

    def test_children_are_separate_and_an_editor_failure_fails_the_build(self):
        with patch.object(subprocess, "run", side_effect=[subprocess.CompletedProcess([], code) for code in (0, 7)]) as run:
            self.assertEqual(build.main(["--write-placements"]), 7)
        prefix = [sys.executable, "-m", "homm4", "--image"]
        self.assertEqual([call.args[0] for call in run.call_args_list],
                         [[*prefix, "game", "build"], [*prefix, "editor", "build", "--write-placements"]])

    def test_fast_never_schedules_a_full_build(self):
        with (patch.object(build.claim_comments, "main", return_value=0), patch.object(build, "make") as make,
              patch.object(build, "all_images") as full, patch.object(build.tables, "has_code", return_value=False),
              patch.object(build.status, "movements"), patch.object(build.debt, "devices", return_value=[])):
            build.main(["--fast", "terrain"])
            image.select(["--image", "editor"])
            build.main(["--fast", "terrain"])
            full.assert_not_called()
            self.assertEqual([call.args[0] for call in make.call_args_list], [["terrain"], ["terrain"]])

    def test_placements_are_checked_after_claims_and_before_scores(self):
        image.select(["--image", "editor"])
        steps = []
        with (patch.object(build.claim_comments, "main", return_value=0), patch.object(build.configure, "configure"),
              patch.object(build, "ninja", side_effect=lambda graph, targets: steps.extend(targets)),
              patch.object(build.placements, "main", side_effect=lambda args: steps.extend(args)),
              patch.object(build.status, "summary", return_value=0)):
            build.main([])
            build.main(["--write-placements"])
        self.assertEqual(steps, ["placements-inputs", "--check", "all", "placements-inputs", "--write", "all"])

    def test_delink_tracks_the_optional_table_of_numeric_operands(self):
        config = build.configure
        path = self.root / "numbers.tsv"
        with (patch.object(tables, "NUMBERS", path), patch.object(config, "name", str),
              patch.object(config.ninja_syntax, "Writer") as writer, patch.object(config.layers, "files", return_value=[]),
              patch.object(tables, "link_order", return_value=[]), patch.object(project, "sources", return_value={})):
            for exists in (False, True):
                if exists:
                    path.touch()
                writer.reset_mock()
                config.graph([])
                inputs, = [call.args[2] for call in writer.return_value.build.call_args_list if call.args[1] == "delink"]
                self.assertEqual(str(path) in inputs, exists)
                self.assertIn(str(tables.RUNTIME_MAP), inputs)

    def test_editor_scores_replace_only_their_own_block(self):
        path = self.root / "README.md"
        path.write_text("before\n<!-- editor-match-score:start -->\nold\n<!-- editor-match-score:end -->\nafter\n")
        total = page.Total(3, 10, {"max": 2, "cur": 1}, 8, {"max": 86.0, "cur": 70.0})
        with patch.object(page, "ROOT", self.root):
            self.assertTrue(page.write_image("editor", total))
            self.assertFalse(page.write_image("editor", total))
            text = path.read_text()
            self.assertTrue(text.startswith("before\n<!-- editor-match-score:start -->"))
            self.assertTrue(text.endswith("<!-- editor-match-score:end -->\nafter\n"))
            self.assertIn("2 / 3", text)
            self.assertIn("1 / 3", text)
            with self.assertRaises(SystemExit):
                page.write_image("another", total)
            self.assertEqual(path.read_text(), text)
