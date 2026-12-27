# New World

This is the hand-edited `new-world` branch: Heroes IV Complete for Linux and
the browser, with one build (CMake, Ninja, Clang, C++20). It must feel like
the original, but it need not do the same to the last digit.
[Porting](docs/porting.md) has the design.

## What must stay

- The rules a player knows: costs, damage, growth, what a skill, a spell or
  a place does, and how strong the computer players are.
- Maps, campaigns and saved games of the original open and play on. Preserve
  file layouts and numeric IDs, and check a record that goes into a file at
  compile time ([tests/engine_types.cpp](tests/engine_types.cpp)).
- Two runs of one recorded session are equal. The tests rest on it.

The last digits of a calculation, the order of equal things and the exact
random sequence may differ from Complete 3.0. A number that no longer fits
its type may not: a player would see it.

## How to work here

- A system's name, header or `#if` stands only in its folder below
  `src/platform`. The game asks through `include/platform`; the test
  `one_door` checks it.
- What the port cannot do yet is reported, never skipped in silence.
- `HOMM4_FIX_BUGS` is on. Add a fix that Windows can use on the engine
  branch, with its entry in [Optional fixes](docs/optional-fixes.md).
- Name integers by size, `i32`, `u8` and so on
  ([Integer types](docs/integer-types.md)). In new code, calculate in
  `double` and use `float` only for what is stored.
- Change only the lines that a change needs. The engine branch is merged in
  here, and reformatted code conflicts with it.
- Test without a window and without sound, with a time limit:
  [Build and run](docs/porting.md#build-and-run).
- A page links to files of this branch only. Link another branch as a whole, and
  only where the text is about that branch.

## Where changes go

Small improvements and fixes that Windows can use belong on
`engine-complete-3.0`. Correct a mistake in the reconstruction on
`decomp-complete-3.0` first. The generated `source-complete-3.0` is the
byte-exact reference.

`homm4 ripple` carries changes between the branches. It runs from a checkout of
`decomp-complete-3.0`, which has its description in `docs/tooling/ripple.md`.
The engine branch comes in with `tools/standard_cxx.py merge` and
`tools/after_merge.sh`.
