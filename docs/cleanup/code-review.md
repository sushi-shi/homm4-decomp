# Files read whole

Most of the cleanup went kind by kind: a search finds the places, and each place is read. This review goes the other way. One
person reads a file from the first line to the last, together with its header, and judges every function as one of its authors
would: could we have written this in 2002? It finds what no search knows, such as a helper written out by hand, a name that
says more than the code does, or a comment that the code contradicts.

```sh
homm4 debt --unread        # the files that nobody has read whole yet, and how many are done
```

**The review has begun.** The first files were read whole on 25 December 2026; `homm4 debt --unread` ends with the number that is done
today. Before that, all but 20 files were read for their names and comments alone, 180 sources
for their style, and nearly all functions that differ from the debug build beside the inline functions of the game. None of these
gave a verdict on the function as source.

## How a file is read

What to look for, and the verdicts, stand in the [era-review](../../.agents/skills/era-review/SKILL.md) skill. The debug build
decides first: 10,182 of 12,912 functions have its size and all its calls at the same places, so their statements are right, and
what is left to judge is names, constants and comments. The others get the full look.

- [config/reviews/files.tsv](../../config/reviews/files.tsv) has a row for each file that was read: its functions, how many
  changed, and in a few words what is left. A file gets its row only when all of it was read.
- A verdict other than "natural" stands with its reason beside the function in `config/inlines/read`
  (`homm4 sema inlines FUNCTION --read --note "..."`).
- What stays open, and why, goes into the table below.

## Findings not applied

| Function | Finding | Why it stays |
| --- | --- | --- |
| `combat_creature.cpp`, its includes | In the debug build the first variable of the file has the number 76, ours has 74: behind `battlefield_size.h` stands one header more that uses up two numbers | No call, type or constant of the unit points to a particular one |
| `t_adventure_frame_listener`, the four empty functions | The Mac version has them between `on_frame_closed` and `stop_listening`, as `on_armies_changed`, `on_materials_changed`, `on_towns_changed`, `close_dialog`. Windows folds them, so its order says nothing | The debug map lacks the class and `homm4 order` finds no difference: only the Mac version speaks for the move |
| `t_mini_map_renderer::t_impl::draw` | The local pointer `layer_map` is tested and used once, and the loop reads the member again. Nobody would take the trouble | Without it, or with it in the loop too, the function is not exact |
| `k_team_view_nothing` in `map_renderer.cpp` and `mini_map_renderer.cpp` | The number is `k_max_players`: only `t_adventure_frame` gives it, under that name. Exact so in both | The two change in one commit, when `map_renderer.cpp` is free |
| `t_mini_map_renderer::t_impl::draw` | The local pointer `tile_color_map` is tested and used once, and the loop reads the member again. Nobody would take the trouble | Without it, or with it in the loop too, the function is not exact |
| `0x0077ed10` `t_map_renderer::t_impl::dirty` | 99.81: a load takes ESI where the original takes EDI. It fell when the unit got `t_map_renderer::set_num_levels` and two constants that asserts of 2002 prove, `k_terrain_subtype_max` and `k_max_tile_vertex_height`; without the constants it is exact | Only the number of symbols in front of it decides: `homm4 vc6 states` makes it exact with 6 to 61 more. Nothing of 2002 is missing in the unit, and what 2002 lacks is new in Complete: the layers of the brushes, the water color, `positive_modulo`, which the machine code proves. In 2002 `isometric_map.h` stood in front of `draw_adventure_tile.h`; that gives all numbers of the headers, but not this function |
| `get_metatile_texture`, both, in `metatile_texture_cache.cpp` | In the debug build the condition of the last assert, `texture_num < get_metatile_texture_count( ... )`, is two bytes longer | Seven other ways to write it are as long as ours, or wrong elsewhere |
| `k_view_cell_shift`, `k_view_cell_size` in `map_renderer.cpp` and `abstract_adventure_map.cpp` | Both files keep the size of a cell for themselves; `adventure_map_view_cell.h` would be the place | `abstract_adventure_map.cpp` was in other hands, and every file that sees the header has to be compiled again |
| `0x00406f00` `t_abstract_adventure_map::stamp_object_image` | `other_object_pos` stands in front of the loop; the debug build declares it inside, with its value | so the function agrees with the debug build in every call, but in the game it costs 9 to 23 tuples too many and falls to 91.87. Without the braces round its nested loops one tuple is still too many. What makes the difference is not found |
| `t_adventure_frame_listener`, the four empty functions | The Mac version has them between `on_frame_closed` and `stop_listening`, as `on_armies_changed`, `on_materials_changed`, `on_towns_changed`, `close_dialog`. Windows folds them, so its order says nothing | This review does not move definitions |
| `t_ai_combat_data_cache::generate_attack_angles` | The point `start` is never used, and two whole numbers beside it hold what it should | With `start.row` and `start.column` in the loops 98.42 |
| `t_password_challenge_listener::wait_for_passwords` `0x007d8e80`, `t_password_entry_listener::wait_for_passwords` `0x007da6f0` | the loop of `is_finished` is written out a second time | the original has it so: the Mac version lacks the second test of `m_is_cancelled`, and a call of `is_finished` is refused by both compilers |
| `send_combat_report` `0x007fc5b0`, `send_prisoner_message` `0x007fe3b0` | `if (!send(...)) return;` as the last statement | the original has it so: the Mac version tests the result of `send` there too, and its frame shows no function that both would copy |
| `t_basic_dialog::add_spell` | 3 bytes longer than in the debug build, all calls equal: one local lies nearer there | six forms with other names and places of `rect` and `origin` give the same length |
| `t_combat_area_shader::set_area` | begins with the body of `clear()`, word for word | `clear(battlefield)` in its place is not exact: the owned pointer's `reset()` is then a call |
| `t_combat_results_listener::apply_results` | `bool is_over` is a local for one test. `battlefield.cpp` and `run_combat.cpp` ask `if (!map->is_game_over())` | The plain test exchanges two operands in the last loop, also with the rest inside of the `if` as there |
| `t_combat_escape_data` | Everybody reads its members but `report_combat_results`, which has three getters | Two of them are needed there: with the members `positions` and `town_names` in their place its two functions are not exact. Nothing shows a getter elsewhere, and no other build has the class |
| `t_simulated_combat::record_results` | the debug build has two calls more: one in front of the loop that revives the heroes, one behind the loop with `consolidate()` | Complete has no trace of them, and nothing says which functions they were |
| `k_map_needs_addition` in `hero_portrait.h` | Three sources read that header only for this text. Its sister `k_map_needs_second_addition` stands in `installed_expansion.h`, where it belongs too | `hero.cpp` would need one include more and the others one less |
| `0x006ee140` `t_dialog_password::ok_clicked` | its last two statements are the body of `close_with_result(1)` | the call in their place is not exact: it takes the budget from the copy of the text in front of it. `cancel_clicked` is therefore written the same way, although there the call gives the same code |

## Errors of the original

They stay in the code under a comment that starts `Retail bug:`. Only what a player can notice goes on
[the page for players](../research/bugs.md) too.
