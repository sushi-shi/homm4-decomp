# Unresolved data fields

Members and enumerators whose size and place are proven and whose meaning is not. Most of them are in classes that Complete
never uses in full: the constructor clears them, or only the size of the class shows them. Their declarations have the
heading `Dead in retail (never used)` or `Dead in retail (never read)` and say what was looked at.

```sh
git grep -nE "m_(unknown|unused)_" include src       # all of them
homm4 debt --sites placeholder                       # those without a reason in config/reviews/debt.tsv
```

## Open fields

Values are written to these, or stand in files, so something can still tell what they were for.

| Owner and field | What is known | What could settle it |
| --- | --- | --- |
| [t_abstract_combat_ai_spell_action::m_unknown_28](../../include/game/abstract_combat_ai_spell_action.h) | `double`, not a number for every plan of the game | a writer in another version |
| [t_adventure_ai::m_unknown_168](../../include/game/adventure_ai.h) | -1, and 0 after the first look at the caravans | the same place in 2.2 or in the Mac version |
| [t_ai_combat_data_cache](../../include/game/ai_combat_data_cache.h), eight members from `0x0f8` to `0x1f0` | `new_action` sets or clears them for each action | a version in which the computer player still reads them |
| [t_adv_tree_of_knowledge::m_unused_flags](../../include/game/adv_tree_of_knowledge.h) | one flag for each player, saved in files, never set | a saved game or a map with a flag that is set |
| [t_adventure_object_memory_cache::m_unused_flag](../../include/game/adventure_object_memory_cache.h) | saved in files, always false | the same |
| [t_combat_creature::m_unused_values](../../include/game/combat_creature.h) | two numbers, saved in files | the same |
| [t_sound_header::m_unknown_c](../../include/game/sound.h) | 1 in every sound but `sound.castle.chaos.die`, which has 3 | the tool that made the sounds, or a reader in 1.0 |
| [t_font::m_unknown_10](../../include/game/font.h) | grows with the height: 11 for 10, 40 for 36 | a comparison with the metrics of the fonts |
| [t_hero::m_unknown_9c](../../include/game/hero.h) | always -1 | a reader in another version |
| [t_adventure_map](../../include/game/adventure_map.h), `m_unknown_e1`, `_e9`, `_23e`, `_39a` | two or three bytes in front of an aligned member: most likely only padding | take them out and compare the size of the class |
| [t_area_effect_shape](../../include/game/area_effect_point.h), values 0 and 1 | nothing makes an area with them | a caller in another version |
| [t_artifact_effect_type](../../include/game/artifact_effect_type.h), `k_artifact_effect_unknown_` | the table can make an effect of each number; no artifact has one | an artifact in the maps or campaigns of another version |

## Completion criteria

A field is done when a definition, an assert, a reader or a file proves its role, its type and its extent. Rename the
declaration and all uses together and write the evidence beside it. A guess that only sounds right stays out: a neutral
name is better than a wrong one. A field that nothing in any version reads stays as it is, with its heading.
