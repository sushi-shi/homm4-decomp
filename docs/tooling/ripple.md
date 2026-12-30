# Rippling changes outward: `homm4 ripple`

## Where changes start

| Change | Pull request base |
| --- | --- |
| Correct a reconstruction, recover a name, improve the matching tools or fix an export | `decomp-complete-3.0` |
| Improve the shared C++ in small steps, silence a compiler warning, add an optional bug fix or work toward C++17 | `engine-complete-3.0` |
| Change what only Linux, the Mac or the browser needs, or the source at large | `new-world` |

`source-complete-3.0` is read-only. Each export removes the matching
machinery and proves that a fresh checkout still reproduces the original
links of the game and of the campaign editor. This checks both executables,
including their original bugs.

`source-complete-3.0` is also the default branch on GitHub. Its README is the
front page of the repository, and a plain `git clone` or a new pull request
starts from it. To work on the reconstruction, name its branch:

```sh
git clone --branch decomp-complete-3.0 https://github.com/sushi-shi/homm4-decomp
gh pr create --base decomp-complete-3.0
```

`Fixes #N` in a commit or a pull request closes the issue only when it reaches
the default branch. No hand-made commit does: an export is one new commit
without the history of `decomp-complete-3.0`, and nothing goes back from engine
or New World into source. Close the issue by hand when the fix is published:

```sh
gh issue close N --comment "Fixed in COMMIT"
```

**Engine keeps Complete compatible.** Keep hand edits small: every line
that differs from source can conflict with the next export. A stronger type
or a simpler loop may change the machine code. A saved game, map or campaign
must still load, and the same inputs must give the same result. Preserve
network and random number behavior. A targeted fix stands behind an opt-in
compile-time switch. Keep the original path as the default, document the
difference and build both settings. A mistake of the reconstruction is not
repaired there: correct it on decomp and run the full sequence.

```text
decomp --export--> source --merge--> engine --merge--> new-world
```

`new-world` is the game and the campaign editor for Linux, the Mac and the browser. It
has one build with a modern compiler, without Visual C++ 6.0 and Wine, and
keeps the feel and the rules of the original rather than its last digits. Of
the original editor it takes the files that know maps and leaves the window of
MFC (its `docs/porting.md`). The engine branch keeps both compilers, so that a
change can be compared with the original there before it goes on.
[config/branches.toml](../../config/branches.toml) defines each step. The
[ripple skill](../../.agents/skills/ripple/SKILL.md) covers the publication
procedure.

```sh
homm4 ripple status --fetch
homm4 ripple export --push            # decomp to source
homm4 ripple merge engine --push      # source to engine
homm4 ripple merge new-world --push   # engine to new-world
homm4 ripple status --fetch
```

Run these commands from the matching checkout. Omit `--push` for a local
run. Start at the branch that owns the change: an edit made on engine needs
no step here until the next export arrives.

## The graph

`[branch.KEY]` gives a branch its `ref`, or `planned = true` until it
exists. `[[edge]]` joins two branches with a `kind`:

| Kind | Edge today | The downstream branch takes upstream's work by |
|---|---|---|
| `export` | decomp -> source | `homm4 clean --publish`: one generated commit on top of the last, recording `Source-Commit: <decomp commit>` ([clean-source.md](clean-source.md#publishing)) |
| `merge` | source -> engine, engine -> new-world | a Git merge of the immediate upstream tip that keeps downstream work, made by the branch's own script where `merge_with` names one ([merge](#merge)) |
| `none` | none | nothing: reported only |

A merge edge can list the files that describe a branch as `own`: the
downstream branch keeps its version of them ([merge](#merge)). An export or
merge edge lists its checks, each run in a fresh checkout of the result:

```toml
[[edge.check]]
name = "byte-exact game"
run = ["nix", "run", ".#exact", "--", "{exe:retail}"]
output = "build/exact/src/game/heroes4-gog.exe"
sha256 = "b7c2f6caeeba640b1c5f1d812b172938bb4dd4ec62e34ec93ad827bd1ffaec87"
```

`{exe:KEY}` is the staged executable of `[inputs.KEY]` in
`config/project.toml`, checked against its pin; `output` and `sha256` name a
file the command must write and its digest; `needs` names a path the tree
must have for the check to apply (the C++17 build of the engine needs
`cmake/clang-cl.cmake`, which arrives with that build). A check runs as from
a fresh shell: only `HOME`, `USER`, the locale, `TERM`, `TZ`, Nix's own
variables, `CMAKE_BUILD_PARALLEL_LEVEL` and `HOMM4_DATA` (an installed game,
which the tests of `new-world` read if it is named) pass through, and `PATH` without
its `/nix/store` entries, so the build shell's toolchain, Wine prefix and
compiler variables cannot stand in for the flake's.

| Edge | Check | What it proves |
|---|---|---|
| decomp -> source | `nix run .#exact -- heroes4.exe` writes `heroes4-gog.exe` with the digest of the original | the exact build of a fresh clone gives the original, byte for byte |
| decomp -> source | `nix run . -- heroes4.exe` | the usual build, which tells LINK nothing, links |
| decomp -> source | `nix run . -- campaign_editor.exe` | so does that of the campaign editor, with nothing of the game's executable |
| decomp -> source | `nix run .#exact -- campaign_editor.exe` writes `campaign_editor.exe` with the digest of the original | the exact build gives the original editor, byte for byte, as `homm4 --image editor link --exact` does here |
| source -> engine | `nix run . -- heroes4.exe` | the engine builds with Visual C++ 6.0 |
| source -> engine | `nix run . -- campaign_editor.exe` | so does its campaign editor, which only that compiler builds: Objective Toolkit is compiled code of Visual C++ 6.0 |
| source -> engine | `nix run .#cxx17 -- heroes4.exe`, once the branch has it | and as C++17 |
| engine -> new-world | `nix run .` | the game and the campaign editor build for Linux and pass their tests; those that open maps run only with `HOMM4_DATA` |

## status

```sh
homm4 ripple status [--fetch] [--json]
```

`--fetch` first updates the remote-tracking refs of every configured branch
that exists on `origin`. The branch table compares each local branch with
`origin`; the edges are judged on the newer of the two (local when they
diverged), so an export made locally and not pushed shows as level on its
edge and as `ahead of origin (not pushed)` in the table.

- **export:** the decomp commit the source tip records against decomp's
  tip, with the number of commits between; when local source differs from
  `origin`'s, a second line says what the pushed one records.
- **merge:** level when the upstream tip is an ancestor of the downstream
  branch; otherwise the number of upstream commits it lacks, or that it
  shares no history with upstream.
- **none:** where the two last shared history and how far upstream moved
  since. It never counts as behind.

Exit 0 when every edge is level and no local branch is ahead of `origin`, 1
when something is behind or not pushed (so the command can gate a release),
2 on an error. `--json` includes each branch's purpose (`about`), local and
origin commits, ahead and behind counts, and each edge's state and summary.

## export

```sh
homm4 ripple export [--push] [--fetch]
```

Run it in a checkout of `decomp-complete-3.0` (the branch, not a lane
branch or a detached HEAD) with nothing uncommitted or untracked, with
the tables that `homm4 clean` reads in `build/`, and with both executables
staged and the editor's objects built (`homm4 --image editor build`): the
[tables of its libraries](clean-source.md#the-campaign-editor) come from
them. It:

1. with `--push`, fetches decomp and source and refuses when the decomp
   commit is not on `origin` yet (push decomp first) or when `origin`'s
   source has commits the local branch lacks (the push would not be a
   fast-forward; a checkout that has never had the branch makes it with
   `git branch source-complete-3.0 origin/source-complete-3.0`). Both
   refusals come before any generation;
2. runs `homm4 clean --publish source-complete-3.0`, which adds the generated
   commit on top of the local source branch, and checks that the tip records
   HEAD. A decomp commit that changes nothing there, such as one of a tool,
   gives a commit with the same tree: the record is what `status` reads;
3. clones the local source branch (`--depth 1`) into
   `build/ripple/export-<time>/clone` and runs the edge's checks there;
4. on success removes the run directory and, with `--push`, searches the
   new commits (below) and pushes `source-complete-3.0` with a plain
   `git push` after checking again that it is a fast-forward. On a failed
   check it puts the local source branch back where it was, keeps the clone
   for inspection and exits 1.

Output and check logs go to the terminal and to
`build/ripple/export-<time>.log`. The checks compile the game and the campaign
editor twice under Wine; run it with `nice -n 19` on a shared machine and set
`CMAKE_BUILD_PARALLEL_LEVEL` to bound the build. A run in a scratch clone
whose `origin` is a bare repository beside it, with a file test in place of
the two builds:

```text
[ripple] $ homm4 clean --publish source-complete-3.0
[clean] build/clean: 1472 files of code, 275,338 lines are now 264,585; 10,449 claims left out
[clean] source-complete-3.0 is now fecc83ac, made from 2e75c2fc. It is local: `git push origin source-complete-3.0` publishes it
[ripple] source-complete-3.0 is fecc83aca (was f943c919f)
[ripple] $ sh -c test -f CMakeLists.txt && test -f flake.nix && ! test -e scripts  (in .../build/ripple/export-20261227-090523/clone)
[ripple] check the tree has its build: passed
[ripple] source-complete-3.0 fecc83aca passed its checks (export of decomp 2e75c2fc0)
[ripple] $ .../search.sh origin source-complete-3.0 f943c919f888... fecc83aca567...
[ripple]   searched 1 commit(s) of source-complete-3.0 for origin
[ripple] pushed source-complete-3.0 f943c919f..fecc83aca to origin
```

## The search before a push

What is pushed can be read by everybody, and it cannot be taken back. So
before `export --push` and `merge --push` send anything, every commit that
`origin` does not have yet is searched, and one finding refuses the push
(exit 2) with the branch left local:

- by the tool itself, for files that are no text: programs, libraries,
  objects, files of the game, archives, pictures and sound, by their
  extension. No branch that readers clone carries one;
- by a program of your own, if you name one: the environment variable
  `HOMM4_RIPPLE_BEFORE_PUSH`, or else the git setting
  `homm4.ripple.before-push` (`git config homm4.ripple.before-push
  /path/to/search`). It is for what must not go online and cannot be listed
  in a public repository: names of people and machines, paths of your disk,
  places of downloads, private notes. That list stays outside the
  repository, with the program.

The program is called in the checkout as

```sh
PROGRAM REMOTE BRANCH OLD NEW
```

with the remote's name, the branch, the commit that the remote has (empty
for a new branch) and the commit that would be pushed. `git rev-list NEW
^OLD` gives the commits to read, their messages included. Whatever it
prints goes into the log; an exit other than 0 refuses the push. Without
such a program the tool says that nothing searched the commits and goes on.

## merge

```sh
homm4 ripple merge engine [--push] [--fetch]
```

Use the short key or the full branch name. The engine merges source and
keeps its hand-edited C++. The branch started once from source's history.

The command checks out the receiving branch at `build/ripple/merge-<key>`.
It can create a local branch from the remote or fast-forward a local branch.
It refuses divergent tips, unrelated histories or a branch checked out
elsewhere. A local merge can include an unpublished upstream commit. With
`--push`, the immediate upstream must already be published. The push is a
fast-forward and requires passing checks in the same run. The merge checks
no digest of the original: machine code may change there.

- **Conflict.** Resolve the files in the reported checkout and run
  `git commit` there. Preserve the intent of both changes. For example, if
  source corrects a comparison that engine has moved into a typed helper,
  apply the correction inside that helper. Never replace the branch with the
  exported tree. Repeat the same command to check the resolved commit.
- **Integer types.** Decomp and source keep `long` and `unsigned`; the engine
  says `i32` and `u32`. An ordinary merge would conflict wherever source
  changed a line with such a type, and could bring old types in without a
  conflict. The edge therefore names the engine's own script:

  ```toml
  merge_with = "tools/fixed_ints.py"
  ```

  The command calls `SCRIPT merge COMMIT` instead of `git merge`. The script
  puts the common ancestor and the upstream into the engine's names first, so
  that only real changes meet, and the command commits the result. Its first
  check is `SCRIPT check`, which finds types that somebody wrote in the old
  way, also while resolving a conflict. `docs/integer-types.md` on the engine
  branch explains the script. A branch without it is merged as usual.
- **Files that differ on purpose.** `README.md` and `AGENTS.md` describe their
  own branch, so each merge edge lists them as `own` and the receiving branch
  keeps its version, also where Git would merge the two without a conflict. The
  command says when the upstream changed one of them: carry over by hand what
  applies.
- **Failed check.** The checkout and merge stay local for inspection.
  Correct the problem on the branch that owns it and run the step again.

