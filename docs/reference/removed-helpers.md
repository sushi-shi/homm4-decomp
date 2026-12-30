# Helpers that went out

Functions of ours that no witness has and that no caller asks for: no address in the game, no name in the debug map, no table of a
class that needs them. Their statements stand in the callers again, or the call goes to the function that was there already. Before
you write such a helper once more, look here for the reason.

| Helper | File | Why it went | Commit |
| --- | --- | --- | --- |
| `t_combat_context_remote::was_cursor_visible` | `src/game/network_combat.cpp` | the body and the name of `t_combat_context::was_cursor_visible`, which is proven, public and not virtual; `receive_combat_start` calls that one now and is exact with it | 41ba53a37 |
| `positive_modulo(int value, int divisor)`, the rest of a division that is never negative | `src/game/map_renderer.cpp` | Only `wrap_draw_helper` called it, and the debug build has no call there. `bit_blt_shroud_with_mask` beside it has the same formula written out: with a call it is 0x2c bytes too short for the debug build. Written out in `wrap_draw_helper` as well, all that expand it stay exact in the game, the campaign editor and the Chinese edition | 218485458 |
| `t_general_page::init_gender_box` | `src/campaign_editor/edit_hero.cpp` | Only `OnInitDialog` called it, and 0x5216c0 is exact with the four lines written there. Its sister `init_hero_class_box` has an address, 0x5229a0 | 85f4cb7d0 |
| `t_skills_page::get_custom_skills` | `src/campaign_editor/edit_hero.cpp` | Only `on_skills_changed` called it, which the compiler expands into 0x525060, 0x525220 and others; all are exact with the condition written there | 85f4cb7d0 |
| `t_general_page::init_owner_box` | `src/campaign_editor/edit_carryover_hero.cpp` | Only `OnInitDialog` called it, and 0x515c10 is exact with the lines written there, as they stand in the garrison's page at 0x51ac80. The army and the town have such a function with an address, 0x507670 and 0x533f80 | 85f4cb7d0 |
| `t_complex_scriptable_properties_events_page::select_category` | `include/campaign_editor/complex_scriptable_properties_events_page.h` | Only `init_category_box` called it, always with the first category; 0x51ce70 is exact with the two lines | 85f4cb7d0 |
| `t_internal_map_data::get_drop_pos` | `src/campaign_editor/map_window.cpp` | Nobody called it, and no table of a class needs it: the owner of the point only hands it over (`remove_drop_pos`) and sets it. No function of the unit moved without it, `read` at 0x5e4ac0 included | 82e34a207 |
