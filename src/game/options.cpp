#include "precompiled.h"

#include "options.h"

#include "configuration.h"
#include "music.h"
#include "sound_configurations.h"

// The speeds are in percent.
int const k_default_army_speed = 150;
int const k_default_combat_speed = 150;
int const k_default_enemy_speed = 200;

static bool g_army_movement_reminder = true;
static int g_army_animation_speed = k_default_army_speed;
static int g_combat_animation_speed = k_default_combat_speed;
static bool g_enable_auto_play = false;
static bool g_enable_shroud = true;
static int g_enemy_animation_speed = k_default_enemy_speed;
static bool g_guard_move_preference = true;
static bool g_show_adventure_animations = true;
static bool g_show_adventure_coordinates = true;
static bool g_show_cheat_menus = false;
static bool g_show_combat_damage = true;
static bool g_show_combat_deaths = true;
static bool g_show_enemy_moves = true;
static bool g_show_combat_movement_shading = false;
static bool g_quick_combat = false;
static bool g_show_combat_grid = false;
static bool g_show_other_combat_text = true;
static bool g_show_move_path = true;

int get_army_animation_speed()
{
	return g_army_animation_speed;
}

int get_combat_animation_speed()
{
	return g_combat_animation_speed;
}

bool get_enable_auto_play()
{
	return g_enable_auto_play;
}

bool get_enable_shroud()
{
	return g_enable_shroud;
}

int get_enemy_animation_speed()
{
	return g_enemy_animation_speed;
}

bool get_guard_move_preference()
{
	return g_guard_move_preference;
}

bool get_show_combat_damage()
{
	return g_show_combat_damage;
}

bool get_show_combat_deaths()
{
	return g_show_combat_deaths;
}

bool get_show_combat_grid()
{
	return g_show_combat_grid;
}

bool get_show_combat_movement_shading()
{
	return g_show_combat_movement_shading;
}

bool get_show_other_combat_text()
{
	return g_show_other_combat_text;
}

void set_army_animation_speed(int speed)
{
	g_army_animation_speed = speed;
	set_config_value("army_speed", g_army_animation_speed);
}

void set_combat_animation_speed(int speed)
{
	g_combat_animation_speed = speed;
	set_config_value("combat_speed", g_combat_animation_speed);
}

void set_enable_auto_play(bool enabled)
{
	g_enable_auto_play = enabled;
}

void set_enable_shroud(bool enabled)
{
	g_enable_shroud = enabled;
	set_config_value("enable_shroud", g_enable_shroud);
}

void set_enemy_animation_speed(int speed)
{
	g_enemy_animation_speed = speed;
	set_config_value("enemy_speed", g_enemy_animation_speed);
}

void set_guard_move_preference(bool enabled)
{
	g_guard_move_preference = enabled;
	set_config_value("guards_move", g_guard_move_preference);
}

void set_quick_combat(bool enabled)
{
	g_quick_combat = enabled;
	set_config_value("quick_combat", g_quick_combat);
}

void set_show_adventure_animations(bool show)
{
	g_show_adventure_animations = show;
	set_config_value("adventure_animations", g_show_adventure_animations);
}

void set_show_cheat_menus(bool show)
{
	g_show_cheat_menus = show;
}

void set_show_combat_damage(bool show)
{
	g_show_combat_damage = show;
	set_config_value("show_combat_damage", g_show_combat_damage);
}

void set_show_combat_deaths(bool show)
{
	g_show_combat_deaths = show;
	set_config_value("show_combat_deaths", g_show_combat_deaths);
}

void set_show_combat_grid(bool show)
{
	g_show_combat_grid = show;
	set_config_value("show_combat_grid", g_show_combat_grid);
}

void set_show_combat_movement_shading(bool show)
{
	g_show_combat_movement_shading = show;
	set_config_value("show_combat_movement_shading", g_show_combat_movement_shading);
}

void set_show_enemy_moves(bool show)
{
	g_show_enemy_moves = show;
	set_config_value("show_enemy_moves", g_show_enemy_moves);
}

void set_show_other_combat_text(bool show)
{
	g_show_other_combat_text = show;
	set_config_value("show_other_combat_text", g_show_other_combat_text);
}

bool use_quick_combat()
{
	return g_quick_combat;
}

void set_show_adventure_coordinates(bool show)
{
	g_show_adventure_coordinates = show;
	set_config_value("show_coordinates", g_show_adventure_coordinates);
}

bool show_adventure_coordinates()
{
	return g_show_adventure_coordinates;
}

void set_army_movement_reminder(bool enabled)
{
	g_army_movement_reminder = enabled;
	set_config_value("army_movement_reminder", g_army_movement_reminder);
}

bool army_movement_reminder()
{
	return g_army_movement_reminder;
}

bool show_adventure_animations()
{
	return g_show_adventure_animations;
}

bool show_cheat_menus()
{
	return g_show_cheat_menus;
}

void set_show_move_path(bool show)
{
	g_show_move_path = show;
	set_config_value("show_move_path", g_show_move_path);
}

bool show_enemy_moves()
{
	return g_show_enemy_moves;
}

bool show_move_path()
{
	return g_show_move_path;
}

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

	if (!get_config_value("army_speed", g_army_animation_speed))
		g_army_animation_speed = k_default_army_speed;
	if (!get_config_value("combat_speed", g_combat_animation_speed))
		g_combat_animation_speed = k_default_combat_speed;
	if (!get_config_value("enemy_speed", g_enemy_animation_speed))
		g_enemy_animation_speed = k_default_enemy_speed;
	if (!get_config_value("quick_combat", quick_combat))
		quick_combat = 0;
	g_quick_combat = quick_combat != 0;
	if (!get_config_value("guards_move", guard_move_preference))
		guard_move_preference = 1;
	g_guard_move_preference = guard_move_preference != 0;
	if (!get_config_value("adventure_animations", show_adventure_animations))
		show_adventure_animations = 1;
	g_show_adventure_animations = show_adventure_animations != 0;
	if (!get_config_value("show_combat_damage", show_combat_damage))
		show_combat_damage = 1;
	g_show_combat_damage = show_combat_damage != 0;
	if (!get_config_value("show_combat_deaths", show_combat_deaths))
		show_combat_deaths = 1;
	g_show_combat_deaths = show_combat_deaths != 0;
	if (!get_config_value("show_enemy_moves", show_enemy_moves))
		show_enemy_moves = 1;
	g_show_enemy_moves = show_enemy_moves != 0;
	if (!get_config_value("show_other_combat_text", show_other_combat_text))
		show_other_combat_text = 1;
	g_show_other_combat_text = show_other_combat_text != 0;
	if (!get_config_value("show_combat_movement_shading", show_combat_movement_shading))
		show_combat_movement_shading = 0;
	g_show_combat_movement_shading = show_combat_movement_shading != 0;
	if (!get_config_value("show_combat_grid", show_combat_grid))
		show_combat_grid = 0;
	g_show_combat_grid = show_combat_grid != 0;
	if (!get_config_value("show_coordinates", show_adventure_coordinates))
		show_adventure_coordinates = 1;
	g_show_adventure_coordinates = show_adventure_coordinates != 0;
	if (!get_config_value("army_movement_reminder", army_movement_reminder))
		army_movement_reminder = 1;
	g_army_movement_reminder = army_movement_reminder != 0;
	if (!get_config_value("show_move_path", show_move_path))
		show_move_path = 1;
	g_show_move_path = show_move_path != 0;
	g_enable_auto_play = enable_auto_play != 0;
	if (!get_config_value("enable_shroud", enable_shroud))
		enable_shroud = 1;
	g_enable_shroud = enable_shroud != 0;
	if (get_config_value("sound_volume", volume))
		set_sound_volume(volume);
	else
		set_sound_volume(0); // the loudest, in hundredths of a decibel
	if (get_config_value("music_volume", volume))
		set_music_volume(volume);
	else
		set_music_volume(0);
}
