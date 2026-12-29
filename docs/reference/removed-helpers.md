# Helpers that are not in the source any more

Functions of ours that no witness has: no address in a program, no name in the debug map, and no caller whose code or whose length
in the debug build asks for the call. Their bodies stand in their callers again. A row stays, so that nobody finds the same helper
twice.

| Helper | File | Why it went | Commit |
| --- | --- | --- | --- |
| `positive_modulo(int value, int divisor)`, the rest of a division that is never negative | `src/game/map_renderer.cpp` | Only `wrap_draw_helper` called it, and the debug build has no call there. `bit_blt_shroud_with_mask` beside it has the same formula written out: with a call it is 0x2c bytes too short for the debug build. Written out in `wrap_draw_helper` as well, all that expand it stay exact in the game, the campaign editor and the Chinese edition | 218485458 |
