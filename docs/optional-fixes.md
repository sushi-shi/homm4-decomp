# Optional engine fixes

[Source guide](README.md) | [Errors in the original game](bugs.md)

[`HOMM4_FIX_BUGS`](../CMakeLists.txt) enables the fixes below together. Its default is `OFF`, and then the game does what the
original does.

In `nix develop` or with the [toolchain configured](../README.md#build-without-nix), use two build directories to compare the same
trigger with fixes off and on.

```sh
cmake -S . -B build/original -G Ninja
cmake -S . -B build/fixed -G Ninja -DHOMM4_FIX_BUGS=ON
cmake --build build/original
cmake --build build/fixed
```

Use separate copies of the same saved game for a comparison. All players of a network game should use the same setting, because
fixes can change the state of the game and what the computer players decide.

There is no fix yet.
