# Helpers that went out

Functions of ours that no witness has and that no caller asks for: no address in the game, no name in the debug map, no table of a
class that needs them. Their statements stand in the callers again, or the call goes to the function that was there already. Before
you write such a helper once more, look here for the reason.

| Helper | File | Why it went | Commit |
| --- | --- | --- | --- |
| `t_combat_context_remote::was_cursor_visible` | `src/game/network_combat.cpp` | the body and the name of `t_combat_context::was_cursor_visible`, which is proven, public and not virtual; `receive_combat_start` calls that one now and is exact with it | 41ba53a37 |
| `positive_modulo(int value, int divisor)`, the rest of a division that is never negative | `src/game/map_renderer.cpp` | Only `wrap_draw_helper` called it, and the debug build has no call there. `bit_blt_shroud_with_mask` beside it has the same formula written out: with a call it is 0x2c bytes too short for the debug build. Written out in `wrap_draw_helper` as well, all that expand it stay exact in the game, the campaign editor and the Chinese edition | 218485458 |
