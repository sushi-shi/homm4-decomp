# Helpers that are not in the source any more

Functions of ours that no witness has: no address in a program, no name in the debug map, and no caller whose code or whose length
in the debug build asks for the call. Their bodies stand in their callers again. A row stays, so that nobody finds the same helper
twice.

| Helper | File | Why it went | Commit |
| --- | --- | --- | --- |
| `positive_modulo(int value, int divisor)`, the rest of a division that is never negative | `src/game/map_renderer.cpp` | Only `wrap_draw_helper` called it. The debug build has no call there, and `bit_blt_shroud_with_mask` has the same formula written out: with a call it is 0x2c bytes too short for the debug build. With the formula written out in both, `t_map_renderer::t_impl::dirty`, which stands behind them, is exact with the compiler of the Chinese edition as well; with the helper it was 98.66 there | |
