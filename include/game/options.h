// What the player has set in the options dialog.
#ifndef OPTIONS_H
#define OPTIONS_H

#include "fixed_ints.h"

// The speeds are in percent, 100 is the normal speed. The enemy's moves are not
// shown at all from 800 on.
bool army_movement_reminder();
i32  get_army_animation_speed();
i32  get_combat_animation_speed();
bool get_enable_auto_play();
bool get_enable_shroud();
i32  get_enemy_animation_speed();
bool get_guard_move_preference();
bool get_show_combat_damage();
bool get_show_combat_deaths();
bool get_show_combat_grid();
bool get_show_combat_movement_shading();
bool get_show_other_combat_text();
void load_options();
void set_army_animation_speed(i32 speed);
void set_army_movement_reminder(bool enabled);
void set_combat_animation_speed(i32 speed);
void set_enable_auto_play(bool enabled);
void set_enable_shroud(bool enabled);
void set_enemy_animation_speed(i32 speed);
void set_guard_move_preference(bool enabled);
void set_quick_combat(bool enabled);
void set_show_adventure_animations(bool show);
void set_show_adventure_coordinates(bool show);
void set_show_cheat_menus(bool show);
void set_show_combat_damage(bool show);
void set_show_combat_deaths(bool show);
void set_show_combat_grid(bool show);
void set_show_combat_movement_shading(bool show);
void set_show_enemy_moves(bool show);
void set_show_move_path(bool show);
void set_show_other_combat_text(bool show);
bool show_adventure_animations();
bool show_adventure_coordinates();
bool show_cheat_menus();
bool show_enemy_moves();
bool show_move_path();
bool use_quick_combat();

#endif
