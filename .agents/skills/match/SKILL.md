---
name: match
description: Reconstruct and byte-match HoMM4 functions or translation units against retail using the debug build of October 2002, VC6 and the Chinese edition as a second target. Use for locating, claiming, matching, or closing a unit.
---

# HoMM4 matching

Recover plausible C++ that reproduces retail bytes. Read the active repository's
`AGENTS.md` for evidence, source ownership, naming and admissibility rules.
VC6 under Wine decides codegen; libclang only serves the tools that read our source.
Use the flags of `config/units.toml`, not hand-picked ones.

## Worktree and baseline

`homm4` works on the checkout that it is started in. Each line of work has its own:
`homm4 worktree new PATH -b BRANCH`. Keep build outputs separate and do not edit
inputs that somebody else is compiling.

`homm4 build --fast <unit>` is the loop: it compiles and compares the unit, and
reports the movements of MAX without banking them. In a new checkout it first
compiles the units that this one refers to. After a change of source, header,
flags, claim or a merge, build the unit again before you use its score. Read the
actual cause of a failing command and repair only what that build needs.

Whole builds, tests and the other checks are held: see
[The order of the work](../../../AGENTS.md#the-order-of-the-work). Reading the
machine code and asking the compiler about one function are part of matching and
stay allowed.

## Evidence and reconstruction

1. **Locate and claim.** `homm4 sema find` and `homm4 sema rva` give the address, the
   unit and the imported name. Tier A and B names are facts, tier C names are
   proposals. Sizes are in `config/retail/functions.tsv`. Write `VA(address, size)`
   above the definition; do not keep a second list.
2. **Read the original and the debug build.** `homm4 sema read` gives the short form
   of the machine code, `homm4 sema c` Ghidra's C, `homm4 sema xref` the callers and
   callees. The debug map gives the size of each function and the
   offsets of its calls in a build without optimization: `homm4 sema shape NAME`
   compiles our source with its flags and compares both. That build comes from the
   1.x branch. A function that agrees with it can still have a statement of the
   expansions in Complete; for one that is not exact, look for that too. For what is
   not in the debug build, say so and use retail and its neighbours.
   The [Mac version](../mac-evidence/SKILL.md) shows the order of statements and
   what stood in which branch.
   `homm4 evidence TARGET...` runs all of this in one pass, with the score, the
   compiler's inline decisions, the Chinese edition and the reading note.
3. **Explain the mismatch.** Start with `homm4 sema diff <target> --summary`, then
   `--structure`, `--branches`, `--calls` or `--source` as it proposes. The source
   lines there are ours, not the original's. `--why-bytes` names the first byte that
   differs. For a large function narrow it with `--base-range` and `--target-range`.
4. **Recover the source.** Write what a developer of 2002 would have written, with
   calls to the helpers that the map names. One body for each helper; its size in the
   kept copy and the decision at each call are separate questions. The size of a gap
   between two calls of the debug build often names the statement: [the
   table](../../../docs/matching/README.md#statements-that-the-release-code-cannot-show).
   When the statements look right, ask the compiler: `homm4 vc6 predict-inline` for a
   call too many or too few, `homm4 vc6 flow` for a shared end, `homm4 vc6 registers`
   for a register or a place in the frame.

A callee without source does not block its caller. Separate missing evidence from a
limit of the compiler that somebody has shown. What is written down about VC6 in
`docs/vc6/` is a hypothesis for your function until the build says so.

## Search meaningful alternatives

There is no driver that tries many spellings. Write each alternative by hand, as a
hypothesis with a reason, and build it.

- `homm4 vc6 cb UNIT FUNCTION --lines` prices each source line for the inliner, and
  `homm4 vc6 predict-inline` says how much the original had left. Two forms with the
  same code can cost different amounts:
  [examples](../../../docs/vc6/inliner.md#the-same-code-at-another-cost).
- `homm4 vc6 states` says what kind of thing is missing: one decision, several, the
  functions in front, or a real difference in the source. Its objects are no match.
- `homm4 second-target` compares our source from the compiler of the Traditional
  Chinese edition with that program. A form that is right with one compiler and
  wrong with the other is not the original's, unless the localizer changed the code.
- If several forms fit everything and nothing tells them apart, take the plainest and
  write above it `chosen, not proven: ... fits as well`. It has to be ordinary code
  that does something. A dummy statement stays out even when it is exact.
- Do not repeat a search that is exhausted; find new evidence first.

## Validation and completion

The loop is evidence, C++, VC6, comparison with retail. Do not write tests or mock
suites for single functions.

The goal is CUR 100% for every function, and MAX counts for now. If an edit
elsewhere moved the compiler's state and a function fell, leave it: its MAX stays.
A proven name, call, type or order never changes for a score. A lower score does not
refute it; check what else is missing.

Finish a change with `homm4 build --fast <unit>` and commit the source, with the
files named. Do not commit the tables of scores. Report the result and what still
differs. Write a failed attempt beside the function only if it saves the next
person work, and a finding about the compiler into `docs/vc6/`.

A unit is closed when every function of its interval has source or a row with a
reason, the comparison has no open `unnamed`, `handler` or `constant` line, and each
function that the debug build has there is found, or has its verdict in
`config/reviews/absent.tsv`.
