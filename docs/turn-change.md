# What stays when the turn passes

[Source guide](README.md)

The screen belongs to one player after the other. This page lists what the adventure screen keeps, who sets it for the next player,
and where that goes wrong. All of it is read in the source of Complete 3.0, and nothing here has been played. The errors carry
`Retail bug:` in the source.

## Questions that look alike

| Question | Whom it means | In a hot seat game |
| --- | --- | --- |
| `get_current_player()` | whose turn it is, also a computer player or one at another computer | the same |
| `get_local_player()` | who sits at this screen; while a computer player moves, the last human | one human at a time |
| `player.is_local()` | whether the player is at this computer | true for **every** human |
| `get_local_player_number(map)`, a function of the adventure window | the first player of this computer in the list, even a computer player | used in the network only |

What one sees belongs to the local player, what one may do to the current one. `can_act()` is no help between them: it says no only
while the turn of another computer is shown, or a replay. Several errors below come from `is_local()` or `get_current_player()` in
the place of `get_local_player()`.

## The way of a turn

1. `end_turn_click()` or, when the time is up, `force_end_turn()`; then `do_end_turn()`. It stops the clock, takes the army and the
   town out of the selection, and clears the path.
2. `set_next_player()`. After the last player of the day the armies without an owner move, and the new day is worked out. All of that
   comes before anybody is told that the turn has passed.
3. A player at another computer gets the map. A computer player moves. For a human `start_human_turn()` shows the new player: lists and
   money, "turn of X" with everything hidden (hot seat), the first army or town, the texts of the day, events, caravans, a new clock.
4. In a hot seat game `request_player()` asks for a human out of turn, when an army attacks him or her.

After loading, `initialize()` makes all windows anew. Nothing is left of the game before.

## The table

| State | Set for the next player | Wrong |
| --- | --- | --- |
| Selected army | `do_end_turn`, `start_human_turn` | `select_army(0)` does nothing while a town is selected: a player without an army can move that of the player before |
| Selected town, army window | `do_end_turn`; always emptied | another resolution during the turn of the opponent makes a window that lets one drag |
| Lists of towns and armies, gold, materials | `start_human_turn`, `retire` | `request_player` only draws them anew: they stay those of the player before |
| Page and place in the lists | start at the top with each new list |  |
| Visible part of the map, team whose map is seen | `t_player_info_hider`, `update` | the new day is worked out before the change: an army that has to leave a Sanctuary is shown to the player before, or to the opponent. After `request_player` the view stays in the upper left corner |
| Path, marks, path finder | `do_end_turn`, `select_army` |  |
| Spell that waits for a target | `end_turn_click`, `select_army` |  |
| Open windows | at the end of the time `close_modal_dialog` | options and saving stay open and hold the turn |
| Windows for looking | they ask for the local player when they open | the information about the scenario asks for the current one: in a network game the goals of the opponent |
| Windows for buying and moving | `can_act()` | Sanctuary and Undead Transformer do not ask. Building a ship takes money and owner from the current player |
| Keys | the pointer must be shown | the button for the end of the turn hears its key also while hidden: while armies without an owner move, it ends the day twice |
| Clicks | nobody asks anything | an own town or army opens with a double click while a computer player moves |
| Keys and clicks that wait | `start_human_turn` and every dialog throw them away |  |
| Clock | stopped in `do_end_turn`, new in `start_human_turn` | an attack just when the time is up: the turn goes on without a clock |
| Music | `select_army`, `select_town`, main menu | `end_turn_click` puts the old one back over it |
| Message about a lost town | sent in a network game | hot seat: the one who took it reads it |
| Text about the victory that is gone |  | for a human nobody asks whose victory it was: the wrong one reads it |
| Winner | the team that is left | not in a network: the current player, who may just have lost |
| Dialogs after a combat: booty, necromancy, new level | `request_player` before a combat that is played | not before a quick combat: whoever sits there decides |
| Replay of the enemy's moves | `on_end_turn` keeps what each player could see |  |
| Undo, list of messages | the game has neither; the chat is that of the network |  |

## Special cases

- **Saved in a combat.** If an army without an owner began it, the rest of the change is done by `resume_turn()`. It
  goes on only for a computer player. A human begins the day without `start_human_turn()`, so nothing of step 3 happens, and the
  events for that day never come.
- **One human left of several.** `is_hotseat()` counts players who have lost as well, so "turn of X" goes on coming.
  Harmless.
- **Retired.** `retire()` calls `request_player` and then sets lists and money itself. That is what the other callers
  lack.
