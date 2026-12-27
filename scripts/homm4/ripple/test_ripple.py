"""`homm4 ripple`: what guards against a wrong push or a lost edit.

Everything runs on temporary repositories with a local bare repository as
`origin`; no network and no compiler. The export's generator and every edge
check are stubs passed in.

    python3 -m unittest discover -s scripts -t scripts
"""
from __future__ import annotations

from pathlib import Path
import subprocess
import tempfile
import unittest

from homm4 import ripple
from homm4.clean import publish
from homm4.core import hold

hold.refuse("a run of the unit tests", "build the unit you work on, `homm4 build --fast UNIT`, and commit it.")

CONFIG = """
remote = "origin"

[branch.decomp]
ref = "decomp-complete-3.0"
[branch.source]
ref = "source-complete-3.0"
[branch.engine]
ref = "engine-complete-3.0"
[branch.new-world]
planned = true

[[edge]]
from = "decomp"
to = "source"
kind = "export"
[[edge.check]]
name = "build"
run = ["true"]

[[edge]]
from = "source"
to = "engine"
kind = "merge"
[[edge.check]]
name = "engine build"
run = ["true"]

[[edge]]
from = "engine"
to = "new-world"
kind = "merge"
"""
DECOMP, SOURCE, ENGINE = "decomp-complete-3.0", "source-complete-3.0", "engine-complete-3.0"


def git(cwd, *argv, input=None):
    return subprocess.run(("git", *argv), cwd=cwd, check=True, text=True, input=input,
                          capture_output=True).stdout.strip()


class Lines(list):
    """A Log sink; keeps the messages without the `[ripple] ` prefix."""

    def __call__(self, line):
        self.append(line.removeprefix("[ripple] "))

    def text(self):
        return "\n".join(self)


def passed(check, tree, root, log):
    return ripple.CheckResult(check, "passed")


def failed(check, tree, root, log):
    return ripple.CheckResult(check, "failed", "exited 1")


class Repo(unittest.TestCase):
    """A work repository on decomp with a bare `origin`."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        base = Path(self.tmp.name)
        self.origin = base / "origin.git"
        git(base, "init", "-q", "--bare", str(self.origin))
        self.root = base / "work"
        self.root.mkdir()
        git(self.root, "init", "-q", "-b", DECOMP)
        git(self.root, "config", "user.name", "Test")
        git(self.root, "config", "user.email", "test@example.invalid")
        git(self.root, "remote", "add", "origin", str(self.origin))
        self.graph = ripple.load(CONFIG)
        self.git = ripple.Git(self.root)
        self.base = self.commit("start", {".gitignore": "build/\n", "src/game/a.cpp": "a1\n"})

    def tearDown(self):
        self.tmp.cleanup()

    def log(self):
        log = ripple.Log(Lines())
        self.addCleanup(log.close)
        return log

    def commit(self, message, files, cwd=None):
        cwd = cwd or self.root
        for name, text in files.items():
            path = Path(cwd) / name
            path.parent.mkdir(parents=True, exist_ok=True)
            if isinstance(text, bytes):
                path.write_bytes(text)
            else:
                path.write_text(text)
        git(cwd, "add", "-A")
        git(cwd, "commit", "-q", "-m", message)
        return git(cwd, "rev-parse", "HEAD")

    def push(self, *refs):
        git(self.root, "push", "-q", "origin", *refs)

    def export(self, decomp, text="int x;\n", name="a.cpp"):
        """A source commit recording `decomp`, on top of the source branch."""
        blob = git(self.root, "hash-object", "-w", "--stdin", input=text)
        tree = git(self.root, "mktree", input=f"100644 blob {blob}\t{name}\n")
        parent = self.git.commit(f"refs/heads/{SOURCE}")
        commit = git(self.root, "commit-tree", tree, *(["-p", parent] if parent else []), "-m",
                     f"{publish.TITLE}\n\n{publish.MARK}\n\nSource-Commit: {decomp}\n")
        git(self.root, "update-ref", f"refs/heads/{SOURCE}", commit)
        return commit

    def generate(self, root, branch, log):
        """What `homm4 clean --publish` does, for a tree of one file."""
        self.generated.append(branch)
        self.export(git(root, "rev-parse", "HEAD"), git(root, "show", "HEAD:src/game/a.cpp") + "\n")


class MergeTests(Repo):
    def setUp(self):
        super().setUp()
        self.first = self.export(self.base)
        git(self.root, "checkout", "-q", "-b", ENGINE, self.first)
        self.engine = self.commit("A type-safe interface", {"engine.h": "enum class Id {};\n"})
        git(self.root, "checkout", "-q", DECOMP)
        self.push(DECOMP, SOURCE, ENGINE)
        git(self.root, "fetch", "-q", "origin")

    def merge(self, push, runner=passed, log=None):
        return ripple.merge(self.root, self.graph, "engine", push=push, fetch_first=False,
                            log=log or self.log(), runner=runner)

    def test_an_export_reaches_the_engine_and_keeps_its_hand_edit(self):
        decomp = self.commit("more", {"src/game/a.cpp": "a2\n"})
        second = self.export(decomp, "int y;\n")
        self.push(DECOMP, SOURCE)

        def check(check, tree, root, log):
            self.assertEqual((tree / "a.cpp").read_text(), "int y;\n")
            self.assertEqual((tree / "engine.h").read_text(), "enum class Id {};\n")
            return ripple.CheckResult(check, "passed")

        log = self.log()
        self.assertEqual(self.merge(push=True, runner=check, log=log), 0, log.out.text())
        engine = git(self.origin, "rev-parse", ENGINE)
        self.assertTrue(self.git.is_ancestor(second, engine))
        self.assertTrue(self.git.is_ancestor(self.engine, engine))
        self.assertIn(f"The export of decomp {decomp[:9]}.",
                      git(self.root, "log", "-1", "--format=%B", engine))
        self.assertFalse((self.root / "build/ripple/merge-engine").exists())
        tips, edges = ripple.collect(self.git, self.graph)
        self.assertEqual(ripple.status_exit(tips, edges), 0)

    def test_the_push_waits_for_the_upstream_push(self):
        self.export(self.commit("more", {"src/game/a.cpp": "a2\n"}), "int y;\n")
        with self.assertRaisesRegex(ripple.RippleError, f"push {SOURCE} first"):
            self.merge(push=True)

    def test_a_conflict_leaves_the_worktree(self):
        git(self.root, "checkout", "-q", ENGINE)
        self.commit("A manual engine edit", {"a.cpp": "int engine;\n"})
        git(self.root, "checkout", "-q", DECOMP)
        self.export(self.commit("more", {"src/game/a.cpp": "a2\n"}), "int y;\n")
        log = self.log()
        self.assertEqual(self.merge(push=False, log=log), 1)
        self.assertIn("conflicts in 1 file(s)", log.out.text())
        tree = self.root / "build/ripple/merge-engine"
        self.assertTrue((tree / "a.cpp").read_text().startswith("<<<<<<<"))
        with self.assertRaisesRegex(ripple.RippleError, "in the middle of a merge"):
            self.merge(push=False)

    def test_a_failed_check_keeps_the_merge_local(self):
        self.export(self.commit("more", {"src/game/a.cpp": "a2\n"}), "int y;\n")
        self.push(DECOMP, SOURCE)
        before = git(self.origin, "rev-parse", ENGINE)
        self.assertEqual(self.merge(push=True, runner=failed), 1)
        self.assertTrue((self.root / "build/ripple/merge-engine").is_dir())
        self.assertEqual(git(self.origin, "rev-parse", ENGINE), before)


class ExportTests(Repo):
    def setUp(self):
        super().setUp()
        self.generated = []

    def run_export(self, push, runner=passed, log=None):
        return ripple.export(self.root, self.graph, push=push, fetch_first=False,
                             log=log or self.log(), generate=self.generate, runner=runner)

    def test_refuses_a_dirty_checkout_and_another_branch(self):
        (self.root / "notes.txt").write_text("x\n")
        with self.assertRaisesRegex(ripple.RippleError, "dirty checkout"):
            self.run_export(push=False)
        (self.root / "notes.txt").unlink()
        git(self.root, "checkout", "-q", "-b", "lane/x")
        with self.assertRaisesRegex(ripple.RippleError, "on lane/x"):
            self.run_export(push=False)
        self.assertEqual(self.generated, [])

    def test_exports_checks_and_pushes_a_fast_forward(self):
        self.push(DECOMP)
        self.assertEqual(self.run_export(push=True), 0)
        source = self.git.commit(f"refs/heads/{SOURCE}")
        self.assertEqual(git(self.origin, "rev-parse", SOURCE), source)
        self.assertEqual(ripple.recorded_source(self.git, source), self.base)
        self.commit("more", {"src/game/a.cpp": "a2\n"})
        self.push(DECOMP)
        self.assertEqual(self.run_export(push=True), 0)
        self.assertEqual(git(self.origin, "rev-parse", f"{SOURCE}^"), source)
        self.assertFalse(any((self.root / "build/ripple").glob("export-*/")))

    def test_refuses_a_push_that_is_not_a_fast_forward(self):
        self.push(DECOMP)
        other = Path(self.tmp.name) / "other"
        git(Path(self.tmp.name), "clone", "-q", str(self.origin), str(other))
        git(other, "checkout", "-q", "--orphan", SOURCE)
        git(other, "-c", "user.name=T", "-c", "user.email=t@e", "commit", "-q",
            "--allow-empty", "-m", "someone else's source")
        git(other, "push", "-q", "origin", SOURCE)
        with self.assertRaisesRegex(ripple.RippleError, "not be a fast-forward"):
            self.run_export(push=True)
        self.assertEqual(self.generated, [])

    def test_refuses_to_push_an_export_of_an_unpushed_decomp_commit(self):
        self.push(DECOMP)
        self.commit("lane work", {"src/game/a.cpp": "a2\n"})
        with self.assertRaisesRegex(ripple.RippleError, f"push {DECOMP} first"):
            self.run_export(push=True)

    def test_a_failed_check_puts_the_branch_back(self):
        self.assertEqual(self.run_export(push=False), 0)
        source = self.git.commit(f"refs/heads/{SOURCE}")
        self.commit("more", {"src/game/a.cpp": "a2\n"})
        self.assertEqual(self.run_export(push=False, runner=failed), 1)
        self.assertEqual(self.git.commit(f"refs/heads/{SOURCE}"), source)


class BeforePushTests(Repo):
    """The search of what the remote does not have yet."""

    def setUp(self):
        super().setUp()
        self.push(DECOMP)
        self.branch = self.graph.branch("source")

    def test_a_file_that_is_no_text_stops_the_push(self):
        self.export(self.base, "MZ", "helper.exe")
        with self.assertRaisesRegex(ripple.RippleError, "carries helper.exe"):
            ripple.push_fast_forward(self.git, self.graph, self.branch, self.log())
        self.assertEqual(git(self.origin, "branch", "--list", SOURCE), "")

    def test_the_users_program_sees_the_new_commits_and_can_refuse(self):
        source = self.export(self.base)
        seen = Path(self.tmp.name) / "seen"
        script = Path(self.tmp.name) / "search.sh"
        script.write_text(f'#!/bin/sh\necho "$@" > {seen}\necho "a private word in $4"\nexit 3\n')
        script.chmod(0o755)
        git(self.root, "config", "homm4.ripple.before-push", str(script))
        log = self.log()
        with self.assertRaisesRegex(ripple.RippleError, "search.sh exited 3"):
            ripple.push_fast_forward(self.git, self.graph, self.branch, log)
        self.assertEqual(seen.read_text().split(), ["origin", SOURCE, source])
        self.assertIn(f"  a private word in {source}", log.out)
        self.assertEqual(git(self.origin, "branch", "--list", SOURCE), "")
        script.write_text("#!/bin/sh\nexit 0\n")
        ripple.push_fast_forward(self.git, self.graph, self.branch, self.log())
        self.assertEqual(git(self.origin, "rev-parse", SOURCE), source)


class ConfigTests(unittest.TestCase):
    def test_the_repository_config_loads(self):
        root = Path(__file__).resolve().parents[3]
        graph = ripple.load_file(root)
        self.assertEqual(graph.only("export").down.ref, SOURCE)
        self.assertEqual(graph.edge_into("engine", "merge").up.ref, SOURCE)
        self.assertTrue(graph.branch("new-world").planned)
        with self.assertRaisesRegex(ripple.RippleError, "is planned"):
            graph.edge_into("new-world", "merge")
        digest = __import__("tomllib").loads((root / "config/project.toml").read_text())
        exact = graph.only("export").checks[0]
        self.assertEqual(exact.sha256, digest["inputs"]["retail"]["sha256"])


if __name__ == "__main__":
    unittest.main()
