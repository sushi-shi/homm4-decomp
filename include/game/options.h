// What the player has set in the options dialog.
#ifndef OPTIONS_H
#define OPTIONS_H

bool get_enable_shroud();
int  get_combat_animation_speed(); // in percent, 100 is the normal speed
bool get_show_combat_damage();
bool get_show_combat_deaths();
bool get_show_combat_grid();
bool get_show_combat_movement_shading();
bool get_show_other_combat_text();
void set_combat_animation_speed(int speed);
void set_show_combat_damage(bool show);
void set_show_combat_deaths(bool show);
void set_show_combat_grid(bool show);
void set_show_combat_movement_shading(bool show);
void set_show_other_combat_text(bool show);
bool show_cheat_menus();

#endif
