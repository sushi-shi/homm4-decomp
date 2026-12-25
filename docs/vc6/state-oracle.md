# Is it the source, or a decision of the compiler?

`homm4 vc6 states TARGET...` takes the decisions of the second pass differently, one at a time, and looks whether the
function becomes the original's. It says what kind of thing the source lacks. It never says that a function is
finished: the same source gives the same decisions, on every machine and with SP4 as with SP5, so a decision that
differs always has a reason in the text.

**"More symbols in front" means first of all an include that the unit lacks, and the numbers of 2002 name it.** An example:
`t_spell_anti_magic::ai_weight` calls two functions in an order that asked for 2,364 symbols more in front. The constants of its
unit stood 3 numbers later in 2002 than ours ([what the numbers of `_$E` say](../matching/README.md#what-the-numbers-of-_e-say)).
`army.h` in its alphabetical place gives the 3 numbers and the order of the two calls. So before a register or an order is
looked at: does the unit have the numbers of 2002? If not, which header gives them, and does it give the function's code too? One
witness alone fits many headers.

```
0x00577ba0  one       29.41%  100.00%  battlefield                  t_battlefield::open_gate  (9 runs)
    site      a call of t_battlefield::mark_gate at line 6
```

| Found | Meaning |
|---|---|
| `unit` | what stands in front of the function in its unit decides; nothing in the function differs |
| `one` | one decision differs, and all other differences follow from it |
| `some` | two or more differ |
| `source` | no decision that the tool knows brings the original; the line shows where the first difference is that stays |

## What it can change

`tools/vc6/shim.c` reads the lines of the file that `VC6_FORCE` names: function, kind and two numbers.

| Kind | The decision | What in the source turns it |
|---|---|---|
| `cost` | so many tuples more or fewer in the function: the budget of its calls | a statement, a getter, a type: the tables in [invisible-cost.md](invisible-cost.md) |
| `site` | one call is copied, or stays a call | the cost of the callee, or an inline call more or fewer in front |
| `color` | the register of a group | whatever makes its priority or its costs: see `homm4 vc6 registers` |
| `priority`, `place` | which of two groups gets its register first, also after a cut | a reference more or fewer, a shorter life, the block that sets the value last |
| `turn` | whose turn it is, EAX, ECX or EDX | a direct read takes a turn, the result of a getter takes none |
| `taken` | the register of a value that is taken out of an instruction | the registers that the code behind it uses |
| `first`, `exchange` | the order of the values and of the places in the frame | size, references, and which one is used last |
| `operands` | the order of the operands of one operation | which of two variables the function mentions first; a function or an expression more in front |
| `end`, `fall`, `exit` | equal ends are joined, an exit is copied | the size of the block, and the function in front of this one |
| `before` | the function in front has the other kind of frame | its exception states, or its order in the unit |
| `phase` | a condition that is known from the start is taken out sooner or later | whether the function is the first of its unit |
| `symbols` | so many symbols more in front of the function | the headers |

## The witnesses for the number of symbols

A function whose code turns with the numbers of the functions that it calls tells how many symbols the original's unit had more
than ours ([regalloc.md](regalloc.md#how-many-symbols-stood-in-front)). These are all in the 20 units with open functions,
measured on 2026-12-25; the exact units were not asked. The table is what this prints, in two minutes:

```
homm4 vc6 symbols --table adventure_ai adventure_map combat_creature combat_spell_single_target combat_window \
    dialog_caravan_creation dialog_view_world player seminary_window
```

| unit | address | function | of all numbers | the original's with so many symbols more |
|:---|:---|:---|---:|:---|
| `adventure_ai` | `0x00484da0` | `t_ai_army_builder::build_initial_armies` | 99.936% | 0 to 45,263, 45,328 to 100,000 |
| `adventure_map` | `0x004d2190` | `t_adventure_map::write` | 99.996% | 0 to 41,781, 41,786 to 100,000 |
| `adventure_map` | `0x004f3cd0` | `t_adventure_tile::operator=` | 29.799% | 0 to 3,190, 42,119 to 68,725, 68,727 |
| `combat_creature` | `0x005eb4a0` | `t_combat_creature::t_combat_creature` | 47.555% | 0 to 15,668, 49,318, 49,320 to 81,203 and 1 more ranges |
| `combat_creature` | `0x005ec320` | `t_combat_creature::get_ai_melee_value_per_hit` | 86.418% | 0 to 48,554, 62,136, 62,138 to 100,000 |
| `combat_creature` | `0x005ec470` | `t_combat_creature::get_ai_ranged_value_per_hit` | 85.902% | 0 to 48,550, 62,648, 62,650 to 100,000 |
| `combat_creature` | `0x005efa80` | `t_combat_creature::project_interference_bonus` | 32.967% | 0 to 7,992, 48,555 to 73,527, 73,529 |
| `combat_creature` | `0x005f2c50` | `t_combat_creature::add_damage` | 50.269% | 0 to 19,165, 53,598 to 84,700, 84,702 |
| `combat_creature` | `0x005f91a0` | `t_combat_creature::get_ai_speed_value` | 61.789% | 0 to 22,301, 48,350 to 87,836, 87,838 |
| `combat_spell_single_target` | `0x006152e0` | `t_spell_aging::get_cancel_weight` | 99.984% | 0 to 33,950, 33,959 to 99,485, 99,487 and 2 more ranges |
| `combat_spell_single_target` | `0x006156e0` | `t_spell_anti_magic::ai_weight` | 86.878% | 0 to 50,709, 50,711, 63,832 and 1 more ranges |
| `combat_spell_single_target` | `0x00617810` | `t_strength_spell::ai_weight` | 99.984% | 0 to 33,922, 33,931 to 99,457, 99,459 and 2 more ranges |
| `combat_spell_single_target` | `0x006179e0` | `t_strength_spell::get_cancel_weight` | 99.984% | 0 to 33,925, 33,934 to 99,460, 99,462 and 2 more ranges |
| `combat_spell_single_target` | `0x00617ef0` | `t_spell_fear::ai_weight` | 98.976% | 0 to 33,737, 34,250 to 99,272, 99,274 and 2 more ranges |
| `combat_spell_single_target` | `0x00618950` | `t_spell_first_strike::get_value` | 96.544% | 0 to 32,521, 34,250 to 98,056, 98,058 and 2 more ranges |
| `combat_spell_single_target` | `0x00619110` | `t_spell_fortune::ai_weight` | 99.984% | 0 to 33,950, 33,959 to 99,485, 99,487 and 2 more ranges |
| `combat_spell_single_target` | `0x006192b0` | `t_spell_fortune::get_cancel_weight` | 99.984% | 0 to 33,950, 33,959 to 99,485, 99,487 and 2 more ranges |
| `combat_spell_single_target` | `0x00619480` | `t_spell_misfortune::ai_weight` | 99.984% | 0 to 33,953, 33,962 to 99,488, 99,490 and 2 more ranges |
| `combat_spell_single_target` | `0x00619580` | `t_spell_misfortune::get_cancel_weight` | 99.984% | 0 to 33,953, 33,962 to 99,488, 99,490 and 2 more ranges |
| `combat_spell_single_target` | `0x00619c40` | `t_spell_disrupting_ray::get_value` | 99.984% | 0 to 33,953, 33,962 to 99,488, 99,490 and 2 more ranges |
| `combat_spell_single_target` | `0x0061f990` | `t_spell_ward::ai_weight` | 99.984% | 0 to 33,950, 33,959 to 99,485, 99,487 and 2 more ranges |
| `combat_spell_single_target` | `0x0061fb80` | `t_spell_ward::get_cancel_weight` | 99.984% | 0 to 33,953, 33,962 to 99,488, 99,490 and 2 more ranges |
| `combat_window` | `0x00631d80` | `t_combat_window::display_creature_action` | 27.844% | 0 to 7,877, 53,448 to 73,412, 73,414 |
| `dialog_caravan_creation` | `0x00688220` | `t_dialog_caravan_creation::init_dialog` | 98.293% | 0 to 17,082, 17,510 to 38,928, 39,354 and 4 more ranges |
| `dialog_view_world` | `0x00702520` | `_Sort_0` | 99.232% | 0 to 30,423, 30,425, 30,680 and 7 more ranges |
| `dialog_view_world` | `0x007029d0` | `_Sort` | 97.696% | 0 to 29,387, 29,389, 30,284 and 10 more ranges |
| `player` | `0x007e4940` | `calculate_battle_victory_points` | 99.808% | 0 to 49,855, 50,048 to 100,000 |
| `seminary_window` | `0x0083d7f0` | `t_seminary_window::t_seminary_window` | 56.069% | 0 to 13,557, 36,582 to 79,092, 79,094 |

**Together they hold for 0 to 3,190 symbols more.** So nothing asks for a further header in all units. The same
range comes again 65,536 further, since a hash has 16 bits.

- **First the unit's own includes, then the common header.** `t_spell_anti_magic::ai_weight` asked for 2,368 or more until
  `combat_spell_single_target` included `army.h`; with the upper end from another unit that looked like a narrow range. Two ends from
  two units make a range only if the same header is missing in both.
- `_Sort_0` of `dialog_view_world` asked for 106, or for 108 or more, until `dialog_view_world.h` included `adventure_map_window.h`.
  What turns is the number of the unit's own `t_compare_depth::get_depth`, so everything in front of it counts and many headers would
  do. The numbers of 2002 choose: the two constants of `tile_size.h` stand at 15 and 16 there, ours stood at 21 and 22. Only two
  headers of the game, included by `dialog_view_world.h` in alphabetical order, give 15 and 16: `adventure_map_window.h`, and
  `adventure_treasure_map.h`, which includes it. In the source file the same include changes nothing in the numbers, since
  `tile_size.h` comes in earlier.
- The upper end rests on `t_adventure_tile::operator=` alone.
- `<windows.h>` adds 40,955 to 45,758. `adventure_map`, `combat_window`, `dialog_caravan_creation`, `dialog_view_world` and `player`
  include it themselves and say nothing about it. `combat_creature` does not: its `add_damage` rules it out, and
  `get_ai_melee_value_per_hit` does so also with the 8,237 of the DirectX headers and the containers on top.
- None of the nine units includes a header of DirectX. Another version of those moves no row.

After a change of the headers run the command again: the rows move by as many symbols as came in front.

## How it searches

It compiles one function alone, behind the one that stands in front of it, from the files that the first pass left
(`VC6_FEED`). A compile takes less than half a second. When this does not give the object of the whole unit, it compiles
the whole unit each time.

The calls come first: the rules of the inline pass say which change gives those of the original. Then it tries each
decision that `homm4 vc6 registers` sees to differ, keeps the few states that are nearest to the original, and goes on
from them, up to ten decisions deep and 300 compiles. Results are kept in `build/vc6/states/`, by the unit's source and
by the tool. A large function takes minutes: with `--seconds 50` the command stops then, and the next one goes on from there.

## Limits

- **`source` is an answer about the tool too.** The control takes a function that matches, breaks one decision in it, and
  lets the tool look for the way back. In 39 functions of nine units 134 breaks changed the code, and the tool undid 131
  of them:

  | Kind | Undone | Kind | Undone |
  |---|---|---|---|
  | `color` | 20 of 20 | `exchange` | 18 of 19 |
  | `turn` | 20 of 20 | `first` | 16 of 17 |
  | `taken` | 19 of 19 | `cost` | 9 of 10 |
  | `priority` | 12 of 12 | `operands` | 5 of 5 |
  | `exit` | 11 of 11 | `end` | 1 of 1 |

  `fall`, `before`, `phase` and `symbols` have no control, and `end` hardly one. The functions had 300 to 1500 bytes. With
  two decisions of different kinds broken at once the tool undid 64 of 68 pairs, in 24 functions of six units. The four that it
  answered with `source` had a `cost`, a `priority` or a `turn` broken together with a register.
- When much code moved, a register is compared with that of another instruction, and the first step goes astray.
- A `cost` says how many tuples, not which. A range that begins above 100 is hardly one statement.
- What it forces is no evidence for a source. An object made this way is thrown away, and no function counts as matched by it.
