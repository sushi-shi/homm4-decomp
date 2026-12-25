#include "precompiled.h"

#include "options.h"

#include "configuration.h"
#include "music.h"
#include "sound_configurations.h"

#include "va.h"

// The speeds are in percent.
int const k_default_army_speed = 150;
int const k_default_combat_speed = 150;
int const k_default_enemy_speed = 200;

DATA(0x00a75644)
static bool g_army_movement_reminder = true;
DATA(0x00a75648)
static int g_army_animation_speed = k_default_army_speed;
DATA(0x00a7564c)
static int g_combat_animation_speed = k_default_combat_speed;
DATA(0x00ac1178)
static bool g_enable_auto_play = false;
DATA(0x00a75650)
static bool g_enable_shroud = true;
DATA(0x00a75654)
static int g_enemy_animation_speed = k_default_enemy_speed;
DATA(0x00a75658)
static bool g_guard_move_preference = true;
DATA(0x00a75659)
static bool g_show_adventure_animations = true;
DATA(0x00a7565a)
static bool g_show_adventure_coordinates = true;
DATA(0x00ac1179)
static bool g_show_cheat_menus = false;
DATA(0x00a7565b)
static bool g_show_combat_damage = true;
DATA(0x00a7565c)
static bool g_show_combat_deaths = true;
DATA(0x00a7565d)
static bool g_show_enemy_moves = true;
DATA(0x00ac117a)
static bool g_show_combat_movement_shading = false;
DATA(0x00ac117b)
static bool g_quick_combat = false;
DATA(0x00ac117c)
static bool g_show_combat_grid = false;
DATA(0x00a7565e)
static bool g_show_other_combat_text = true;
DATA(0x00a7565f)
static bool g_show_move_path = true;

VA(0x007c8e90, 0x6)
int get_army_animation_speed()
{
	return g_army_animation_speed;
}

VA(0x007c8ea0, 0x6)
int get_combat_animation_speed()
{
	return g_combat_animation_speed;
}

VA(0x007c8eb0, 0x6)
bool get_enable_auto_play()
{
	return g_enable_auto_play;
}

VA(0x007c8ec0, 0x6)
bool get_enable_shroud()
{
	return g_enable_shroud;
}

VA(0x007c8ed0, 0x6)
int get_enemy_animation_speed()
{
	return g_enemy_animation_speed;
}

VA(0x007c8ee0, 0x6)
bool get_guard_move_preference()
{
	return g_guard_move_preference;
}

VA(0x007c8ef0, 0x6)
bool get_show_combat_damage()
{
	return g_show_combat_damage;
}

VA(0x007c8f00, 0x6)
bool get_show_combat_deaths()
{
	return g_show_combat_deaths;
}

VA(0x007c8f10, 0x6)
bool get_show_combat_grid()
{
	return g_show_combat_grid;
}

VA(0x007c8f20, 0x6)
bool get_show_combat_movement_shading()
{
	return g_show_combat_movement_shading;
}

VA(0x007c8f30, 0x6)
bool get_show_other_combat_text()
{
	return g_show_other_combat_text;
}

VA(0x007c8f40, 0x1a)
void set_army_animation_speed(int speed)
{
	g_army_animation_speed = speed;
	set_config_value("army_speed", g_army_animation_speed, true);
}

VA(0x007c8f60, 0x1a)
void set_combat_animation_speed(int speed)
{
	g_combat_animation_speed = speed;
	set_config_value("combat_speed", g_combat_animation_speed, true);
}

VA(0x007c8f80, 0xa)
void set_enable_auto_play(bool enabled)
{
	g_enable_auto_play = enabled;
}

VA(0x007c8f90, 0x1f)
void set_enable_shroud(bool enabled)
{
	g_enable_shroud = enabled;
	set_config_value("enable_shroud", g_enable_shroud, true);
}

VA(0x007c8fb0, 0x1a)
void set_enemy_animation_speed(int speed)
{
	g_enemy_animation_speed = speed;
	set_config_value("enemy_speed", g_enemy_animation_speed, true);
}

VA(0x007c8fd0, 0x1f)
void set_guard_move_preference(bool enabled)
{
	g_guard_move_preference = enabled;
	set_config_value("guards_move", g_guard_move_preference, true);
}

VA(0x007c8ff0, 0x1f)
void set_quick_combat(bool enabled)
{
	g_quick_combat = enabled;
	set_config_value("quick_combat", g_quick_combat, true);
}

VA(0x007c9010, 0x1f)
void set_show_adventure_animations(bool show)
{
	g_show_adventure_animations = show;
	set_config_value("adventure_animations", g_show_adventure_animations, true);
}

VA(0x007c9030, 0xa)
void set_show_cheat_menus(bool show)
{
	g_show_cheat_menus = show;
}

VA(0x007c9040, 0x1f)
void set_show_combat_damage(bool show)
{
	g_show_combat_damage = show;
	set_config_value("show_combat_damage", g_show_combat_damage, true);
}

VA(0x007c9060, 0x1f)
void set_show_combat_deaths(bool show)
{
	g_show_combat_deaths = show;
	set_config_value("show_combat_deaths", g_show_combat_deaths, true);
}

VA(0x007c9080, 0x1f)
void set_show_combat_grid(bool show)
{
	g_show_combat_grid = show;
	set_config_value("show_combat_grid", g_show_combat_grid, true);
}

VA(0x007c90a0, 0x1f)
void set_show_combat_movement_shading(bool show)
{
	g_show_combat_movement_shading = show;
	set_config_value("show_combat_movement_shading", g_show_combat_movement_shading, true);
}

VA(0x007c90c0, 0x1f)
void set_show_enemy_moves(bool show)
{
	g_show_enemy_moves = show;
	set_config_value("show_enemy_moves", g_show_enemy_moves, true);
}

VA(0x007c90e0, 0x1f)
void set_show_other_combat_text(bool show)
{
	g_show_other_combat_text = show;
	set_config_value("show_other_combat_text", g_show_other_combat_text, true);
}

VA(0x007c9100, 0x6)
bool use_quick_combat()
{
	return g_quick_combat;
}

VA(0x007c9110, 0x1f)
void set_show_adventure_coordinates(bool show)
{
	g_show_adventure_coordinates = show;
	set_config_value("show_coordinates", g_show_adventure_coordinates, true);
}

VA(0x007c9130, 0x6)
bool show_adventure_coordinates()
{
	return g_show_adventure_coordinates;
}

VA(0x007c9140, 0x1f)
void set_army_movement_reminder(bool enabled)
{
	g_army_movement_reminder = enabled;
	set_config_value("army_movement_reminder", g_army_movement_reminder, true);
}

VA(0x007c9160, 0x6)
bool army_movement_reminder()
{
	return g_army_movement_reminder;
}

VA(0x007c9170, 0x6)
bool show_adventure_animations()
{
	return g_show_adventure_animations;
}

VA(0x007c9180, 0x6)
bool show_cheat_menus()
{
	return g_show_cheat_menus;
}

VA(0x007c9190, 0x1f)
void set_show_move_path(bool show)
{
	g_show_move_path = show;
	set_config_value("show_move_path", g_show_move_path, true);
}

VA(0x007c91b0, 0x6)
bool show_enemy_moves()
{
	return g_show_enemy_moves;
}

VA(0x007c91c0, 0x6)
bool show_move_path()
{
	return g_show_move_path;
}

VA(0x007c91d0, 0x323)
void load_options()
{
	int quick_combat = 0;
	int show_adventure_coordinates = 0;
	int army_movement_reminder = 0;
	int show_move_path = 0;
	int enable_shroud = 1;
	int show_adventure_animations = 1;
	int show_combat_damage = 1;
	int show_combat_deaths = 1;
	int show_enemy_moves = 1;
	int show_other_combat_text = 1;
	int show_combat_movement_shading = 0;
	int show_combat_grid = 0;
	int enable_auto_play = 0;
	int guard_move_preference;
	int volume;

	if (!get_config_value("army_speed", g_army_animation_speed, true))
		g_army_animation_speed = k_default_army_speed;
	if (!get_config_value("combat_speed", g_combat_animation_speed, true))
		g_combat_animation_speed = k_default_combat_speed;
	if (!get_config_value("enemy_speed", g_enemy_animation_speed, true))
		g_enemy_animation_speed = k_default_enemy_speed;
	if (!get_config_value("quick_combat", quick_combat, true))
		quick_combat = 0;
	g_quick_combat = quick_combat != 0;
	if (!get_config_value("guards_move", guard_move_preference, true))
		guard_move_preference = 1;
	g_guard_move_preference = guard_move_preference != 0;
	if (!get_config_value("adventure_animations", show_adventure_animations, true))
		show_adventure_animations = 1;
	g_show_adventure_animations = show_adventure_animations != 0;
	if (!get_config_value("show_combat_damage", show_combat_damage, true))
		show_combat_damage = 1;
	g_show_combat_damage = show_combat_damage != 0;
	if (!get_config_value("show_combat_deaths", show_combat_deaths, true))
		show_combat_deaths = 1;
	g_show_combat_deaths = show_combat_deaths != 0;
	if (!get_config_value("show_enemy_moves", show_enemy_moves, true))
		show_enemy_moves = 1;
	g_show_enemy_moves = show_enemy_moves != 0;
	if (!get_config_value("show_other_combat_text", show_other_combat_text, true))
		show_other_combat_text = 1;
	g_show_other_combat_text = show_other_combat_text != 0;
	if (!get_config_value("show_combat_movement_shading", show_combat_movement_shading, true))
		show_combat_movement_shading = 0;
	g_show_combat_movement_shading = show_combat_movement_shading != 0;
	if (!get_config_value("show_combat_grid", show_combat_grid, true))
		show_combat_grid = 0;
	g_show_combat_grid = show_combat_grid != 0;
	if (!get_config_value("show_coordinates", show_adventure_coordinates, true))
		show_adventure_coordinates = 1;
	g_show_adventure_coordinates = show_adventure_coordinates != 0;
	if (!get_config_value("army_movement_reminder", army_movement_reminder, true))
		army_movement_reminder = 1;
	g_army_movement_reminder = army_movement_reminder != 0;
	if (!get_config_value("show_move_path", show_move_path, true))
		show_move_path = 1;
	g_show_move_path = show_move_path != 0;
	g_enable_auto_play = enable_auto_play != 0;
	if (!get_config_value("enable_shroud", enable_shroud, true))
		enable_shroud = 1;
	g_enable_shroud = enable_shroud != 0;
	if (get_config_value("sound_volume", volume, true))
		set_sound_volume(volume);
	else
		set_sound_volume(0);
	if (get_config_value("music_volume", volume, true))
		set_music_volume(volume);
	else
		set_music_volume(0);
}
