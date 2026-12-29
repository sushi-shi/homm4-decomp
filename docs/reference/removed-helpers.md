# Helpers that went out

Functions of ours that no witness has and that no caller asks for: no address in the game, no name in the debug map, no table of a
class that needs them. Their statements stand in the callers again, or the call goes to the function that was there already. Before
you write such a helper once more, look here for the reason.

| Helper | File | Why it went | Commit |
| --- | --- | --- | --- |
| `t_combat_context_remote::was_cursor_visible` | `src/game/network_combat.cpp` | the body and the name of `t_combat_context::was_cursor_visible`, which is proven, public and not virtual; `receive_combat_start` calls that one now and is exact with it | "One question for the cursor of a combat is enough" |
