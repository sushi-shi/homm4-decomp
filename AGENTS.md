# Complete 3.0 engine

This is the hand-edited `engine-complete-3.0` branch. Keep changes small
and reviewable. The default game should behave like the English Complete 3.0
release. Machine code may change.

## Compatibility

- Prefer clearer control flow, safer interfaces and incremental C++17
  migration. Keep the Visual C++ 6.0 and Clang C++17 builds working. Both use
  the standard library of Visual C++ 6.0. The campaign editor, which compiles
  over 100 files of `src/game` again, has the first of the two builds
  ([The campaign editor](docs/campaign-editor.md)).
- Preserve file layouts, numeric IDs, maps, campaigns, saved games, network
  messages and random number consumption. For example, an early return that
  skips a random draw can change every later battle roll. Keep the results of
  floating-point arithmetic, which the computer players compare.
- Floating point: the original works every float expression out in double and
  rounds it only where it stores the value. Keep a multiplication by a
  reciprocal (`x * 0.01f`, `x * (1.0 / 200.0)`) as it is: the original never
  divides by a constant, and the quotient differs in the last bit. In new
  code, calculate in `double`, use `float` only for what is stored, and take
  a number that can pass the range of `int` through a 64-bit integer first.
- Name integers by size, `i32`, `u8` and so on ([Integer types](docs/integer-types.md)).
  Merge a branch that has the original types with `tools/fixed_ints.py merge`.
- Keep documented bugs in the default build. Use `#if HOMM4_FIX_BUGS` for all
  optional fixes. Document each trigger in
  [Optional fixes](docs/optional-fixes.md) and check both settings. The switch
  defaults to off.
- Build with the commands in [README.md](README.md). Exercise the changed
  behavior against the reference where possible.
- Change only the lines that a change needs. Each export of the generated
  branch is merged in here, and reformatted code conflicts with it.
- A page links to files of this branch only. Link another branch as a whole, and
  only where the text is about that branch.

## Where changes go

Base compatible engine PRs on `engine-complete-3.0`. Correct a mistake in
the reconstruction on `decomp-complete-3.0` first. The generated
`source-complete-3.0` is the byte-exact reference.

`homm4 ripple` carries changes between the branches. It runs from a checkout of
`decomp-complete-3.0`, which has its description in `docs/tooling/ripple.md`.
Merge source into engine and adapt incoming fixes to the hand-edited code.
Never regenerate this branch.
