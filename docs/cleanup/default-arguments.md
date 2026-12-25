# Default arguments

`set_center_horizontal(true)` stood in the source 225 times, and never with another value. Nobody writes a parameter like that
225 times unless it has a default. So 36 functions got one, for 43 parameters, and their calls say only what is special:

```cpp
dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);     // before
dialog->open(get_dialog_bottom(point));                                  // now
```

**These defaults are chosen, not proven, and nothing can prove them.** The compiler puts the value into the call, so a call
with a default and one that writes the value out give the same code. The names of 2002 and its map do not show a default either.

## How they were chosen

A parameter got a default if all of this is so:

- It is the last one, or only others with a default follow.
- The function has at least 20 calls, and at least 85 of 100 pass the same value. For most it is more than 95.
- The call still says what it does without the value. `set_center_vertical()` does.

| Function | Default | Calls that pass it |
| --- | --- | --- |
| `t_bitmap_layer_window` constructor | `use_layer_origin = true` | 542 of 572 |
| `t_text_window` constructor | `scrolls_by_itself = false, start_at_bottom = false` | 354 of 358 |
| `t_text_window::set_center_horizontal`, `set_center_vertical` | `center = true` | 225 of 225, 92 of 92 |
| `t_window::close` | `for_children = true` | 248 of 249 |
| `t_window::run_modal` | `keep_handlers = false` | 200 of 206 |
| `t_window::move` with a rectangle | `move_children = true` | 57 of 58 |
| `t_window::set_cursor` | `for_children = true` | 21 of 21 |
| `t_sound::play` | `loop = false, fade_in = false` | 100 of 103 |
| `t_key_event` constructor with a key code | `modifiers = 0` | 98 of 100 |
| `t_key_event::check_key_event` with a key code, with a character | `modifiers = 0` | 29 of 30, 26 of 34 |
| `t_basic_dialog::open` | `with_sizes = false` | 42 of 44 |
| `t_basic_dialog::open` with a point | `center_horizontal = true, vertical_alignment = k_align_bottom, with_sizes = false` | 43 of 47 |
| `t_basic_dialog::set_text` | `justification = k_justify_center` | 91 of 95 |
| `t_scroll_menu::add_item` | `help_text = ""` | 68 of 77 |
| `t_network_manager::send` | `in_one_piece = false, returns_at_once = true` | 66 of 69 |
| `get_total_hits` of what can be attacked | `permanent = false, ignored_spell = k_spell_none` | 67 of 68 |
| `get_name` of the creatures and heroes | `count = -1` | 96 of 101 |
| `t_abstract_combat_creature::get_spell_power` | `number = -1` | 44 of 48 |
| `t_creature_array::add` with a type | `index = -1` | 47 of 54 |
| `t_creature_array_window` constructor | `allow_drags = true` | 26 of 28 |
| `t_creature_array_window::update` | `dragging = false` | 37 of 38 |
| `spell_is` | `all = false` | 34 of 35 |
| `ok_dialog` with a point | `title = "", has_default_result = false` | 28 of 34 |
| `set_current_action` of the battlefield, of an actor | `frame = 0` | 20 of 20, 9 of 11 |
| `get_spell_effect` of `default_artifacts.cpp` | `amount = 0` | 27 of 27 |
| `get_config_value`, `set_config_value`, all eight | `for_user = true` | 63 of 63 |

Four of them miss a number of the rule, and each has a sister that decided it: `check_key_event` with a character is like the
constructor, which had its default already; `ok_dialog` with a point is like the one without; an actor is like the battlefield;
and of the eight functions for the settings some have few calls or none.

A virtual function has the same default in every class. Otherwise the value would depend on the type of the pointer.

## Those without one

- `t_bitmap_layer_window::set_bitmap` (`false` in 43 of 46): the constructor has `true` for the parameter of the same name. Two
  defaults that disagree within one class mislead the reader.
- `t_text_window::set_justification` (centered in 75 of 79): `set_justification()` does not say which.
- The priority of a `t_combat_action_message` (81 of 89): it is a rank among others, and the reader has to see it.
- The source of the spell in `t_combat_creature::set_spell` (23 of 27): the calls differ where it matters.
- `t_creature_array::add` with a stack (`-1` in 15 of 30), `with_article` in `get_name`: the calls differ.
- Functions with fewer than 20 calls: too few to see a habit.

## Keeping it so

`homm4 debt` counts the calls that write a default out, as the kind "argument like the default".

```sh
homm4 defaults            # lists them
homm4 defaults --fix      # leaves these arguments out
```

The command goes by the headers and changes only the calls. So after a merge, run it again instead of resolving conflicts by hand.
The first argument of a constructor stays, because `t_type name()` would declare a function.
