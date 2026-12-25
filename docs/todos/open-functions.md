# Open functions

Functions whose code is not yet the original's. `homm4 status update` writes the first two columns from the banked scores and
leaves the others as they are; `homm4 status functions --non-exact` gives the scores. What was tried stands beside each function
in the source, in the paragraph `Evidence:`.

"Decision" is the answer of `homm4 vc6 states` ([what it means](../vc6/state-oracle.md)): `one` if one decision of the
compiler brings the original, `source` if none does.

| Function | Unit | Decision | What is left |
| --- | --- | --- | --- |
| `0x004a48d0` `t_adventure_frame::~t_adventure_frame` | `adventure_frame` | one | one register: ECX for the address of a member, ours takes EAX |
| `0x004c4a50` `t_adventure_frame::evaluate_victory_condition` | `adventure_frame` | source | one place in the frame |

## How a row is closed

The row goes away with the next banked scores once the function is exact. A function that fell because something proven came into
its text gets a row again: the proven part stays, and what else is missing has to be found. A form that is there only for the
bytes closes a row only as a [flagged lever](../cleanup/levers.md), and the search goes on there.
