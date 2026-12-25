# Open functions

Functions whose code is not yet the original's. `homm4 status update` writes the first two columns from the banked scores and
leaves the others as they are; `homm4 status functions --non-exact` gives the scores. What was tried stands beside each function
in the source, in the paragraph `Evidence:`.

"Decision" is the answer of `homm4 vc6 states` ([what it means](../vc6/state-oracle.md)): `one` if one decision of the
compiler brings the original, `source` if none does.

| Function | Unit | Decision | What is left |
| --- | --- | --- | --- |
| `0x0047b720` `t_adventure_ai::do_turn` | `adventure_ai` | | every other statement agrees with 2002; the five calls of the debug build are in no release (1.0, 1.x, Complete, the Mac). Where they stand 62 to 74 tuples of cost and about 19 lines are missing here, so a block that a constant switches off is still in the source of Complete ([its three signs](../vc6/inliner.md)); with invented calls in such a block the function is exact. Which functions they are is not known. The unnamed function `0x0047bd00` behind it is no lost source: it ends the static mark of the `PROFILE_BLOCK` in `do_turn`, and nothing else refers to it |
| `0x004a48d0` `t_adventure_frame::~t_adventure_frame` | `adventure_frame` | one | one register: ECX for the address of a member, ours takes EAX |
| `0x004bd620` `t_adventure_frame::menu_click` | `adventure_frame` | source | the original costs 1 to 6 tuples more and joins the ends of the last two arms |
| `0x004c4a50` `t_adventure_frame::evaluate_victory_condition` | `adventure_frame` | source | one place in the frame |
| `0x006e48e0` `t_network_setup::process_message` | `dialog_network_setup` | source | the constructor of the failure is a call at the difficulty in the original, ours is copied: 132 to 176 of the budget too many. No helper that other units share can cost more. Several sums of inline functions of this class are exact, all with `set_alignment` and `add_player`, but nothing else speaks for them; the note at the function has the costs |
| `0x00707a90` `draw_adventure_tile_4_bit_mask` | `draw_adventure_tile` | source | in the right half EBX stays free in the inner loop until a mask is loaded into it; ours gives it to the light. The note at the function says what has been tried; 133 pairs of such changes (order of the locals, spelling of the statement that draws, form of `do_apply_lighting`) are no nearer either, in the game and in the campaign editor |

## How a row is closed

The row goes away with the next banked scores once the function is exact. A function that fell because something proven came into
its text gets a row again: the proven part stays, and what else is missing has to be found. A form that is there only for the
bytes closes a row only as a [flagged lever](../cleanup/levers.md), and the search goes on there.
