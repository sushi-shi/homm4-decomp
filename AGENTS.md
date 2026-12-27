# Complete 3.0 engine

This is the hand-edited `engine-complete-3.0` branch. Keep changes small
and reviewable. The default game should behave like the English Complete 3.0
release. Machine code may change.

## Compatibility

- Prefer clearer control flow, safer interfaces and incremental C++17
  migration. Keep the Visual C++ 6.0 and Clang C++17 builds working. Both use
  the standard library of Visual C++ 6.0.
- Preserve file layouts, numeric IDs, maps, campaigns, saved games, network
  messages and random number consumption. For example, an early return that
  skips a random draw can change every later battle roll. Keep the results of
  floating-point arithmetic, which the computer players compare.
- Keep documented bugs in the default build. Use `#if HOMM4_FIX_BUGS` for all
  optional fixes. Document each trigger in
  [Optional fixes](docs/optional-fixes.md) and check both settings. The switch
  defaults to off.
- Build with the commands in [README.md](README.md). Exercise the changed
  behavior against the reference where possible.
- Change only the lines that a change needs. Each export of the generated
  branch is merged in here, and reformatted code conflicts with it.

## Where changes go

Base compatible engine PRs on `engine-complete-3.0`. Correct a mistake in
the reconstruction on `decomp-complete-3.0` first. The generated
`source-complete-3.0` is the byte-exact reference.

The [publication commands](https://github.com/sushi-shi/homm4-decomp/blob/decomp-complete-3.0/docs/tooling/ripple.md)
run from a checkout of `decomp-complete-3.0`. Merge source into engine and
adapt incoming fixes to the hand-edited code. Never regenerate this branch.
