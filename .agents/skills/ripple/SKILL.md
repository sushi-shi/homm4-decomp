---
name: ripple
description: Carry reconstruction or shared engine changes through the repository branches with `homm4 ripple` and report what is behind. Use after merging lanes, when publishing or exporting, when asked whether source or engine are up to date, or when a change has to reach a downstream branch.
---

# Ripple a change outward

[config/branches.toml](../../../config/branches.toml) defines the branches
and checks. See [the tool guide](../../../docs/tooling/ripple.md) for all
edges.

```text
decomp --export--> source --merge--> engine --merge--> new-world
```

Start a reconstruction, matching tool or export fix on `decomp-complete-3.0`.
The generated `source-complete-3.0` proves the exact links of the game and
of the campaign editor, and never takes hand edits. Small C++ improvements, fixed compiler warnings, optional
bug fixes and C++17 work go directly to `engine-complete-3.0`. Keep Complete
behavior, file formats, network compatibility and original bugs by default.
Gate targeted fixes behind opt-in compile-time switches and build both
settings. Send a mistake of the reconstruction that is found downstream to
decomp. What only Linux, the Mac or the browser needs goes to `new-world`.

## Order

1. Run `homm4 ripple status --fetch` in the matching checkout.
2. Publish the change on its owning branch. For decomp work, run `export`,
   then `merge engine`, then `merge new-world`. Each step needs its upstream
   pushed before `--push`.
3. Report a planned branch without acting on it.
4. Finish with `homm4 ripple status --fetch`. It exits 0 when all branches
   are level.

## Source (export)

In a clean checkout of the `decomp-complete-3.0` branch itself:

```sh
nice -n 19 homm4 ripple export          # generate, publish locally, check a fresh clone
nice -n 19 homm4 ripple export --push   # the same, then a fast-forward push
```

Before it, build the editor's objects with `homm4 --image editor build`: the
generator takes the tables of the editor's libraries from them. The checks
prove that a fresh clone of the generated tree builds the byte-exact game and
the byte-exact campaign editor (`nix run .#exact`, each with the SHA-256 of
`config/project.toml`) and that the usual build of each links. Do not take a
check out to get an export through. On a failure the local source branch is put
back and the clone stays under `build/ripple/export-*/clone`: find the cause
there, fix it in the decomp source or the generator (`scripts/homm4/clean`)
on decomp, merge it and export again. Never commit to the source branch.

## Engine (merge)

```sh
homm4 ripple merge engine --push
```

Omit `--push` for a local run. The branch is hand-edited. It merges source,
then builds the game and the campaign editor with `nix run .`, and the game as
C++17 with `nix run .#cxx17`. Changed machine code is allowed. Check
behavior and file compatibility for the affected code.

Source keeps the original integer types and the engine names them by size.
The command merges with the engine's `tools/fixed_ints.py`, which converts
what comes in, and its first check finds old types that are left. Write the
engine's names when you resolve a conflict.

What the exact build alone needs (`docs/exact-build.md`, the tables of
`cmake/exact-link` and `cmake/campaign_editor/exact-link`, the two
`names-in-front.tsv` beside them with `tools/heroes4/names_in_front.py`, `tools/compare.py`)
stays out of the engine: remove it again when the merge brings it.

On conflicts, keep the intent of both changes. Adapt source fixes to engine
refactors in `build/ripple/merge-engine`. Never replace the branch with the
exported tree. Commit the resolution in that checkout and repeat the same
command for the checks and push.

## New World (merge)

```sh
HOMM4_DATA=/path/to/heroes4 homm4 ripple merge new-world --push
```

The branch converts both sides with its `tools/standard_cxx.py`, and removes
at the end what `tools/removed-paths.txt` names: the files of Windows, among
them the window of the campaign editor. A file of the editor that is new and
needs no MFC belongs in the list of `src/editor/CMakeLists.txt`, another one in
that of the removed paths; the configuration stops until it is in one of them.
With `HOMM4_DATA` the check also opens and saves the installed maps.

## Before a push

Every commit that the remote lacks is searched first: by the tool for files
that are no text, and by the user's own program for private things, if
`HOMM4_RIPPLE_BEFORE_PUSH` or `git config homm4.ripple.before-push` names
one. A finding refuses the push. Do not push around it, and do not copy the
program's word list into the repository.

## Never

- Edit or commit to `source-complete-3.0` by hand.
- Force-push `decomp-complete-3.0`, `source-complete-3.0` or
  `engine-complete-3.0`, or push one around `homm4 ripple` before its check
  and its search have run.
- Push at all unless the project's owner has said so.
- Act on a planned branch.

## Report

Per edge: what moved and from which commit to which (`old..new`, pushed or
local), the checks that ran and their result, and what is still behind and
why (a conflict waiting in `build/ripple/...` or a failed check). End with
the last `homm4 ripple status` output.
