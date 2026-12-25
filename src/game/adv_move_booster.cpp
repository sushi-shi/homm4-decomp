#include "precompiled.h"

#include "adv_move_booster.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "army.h"
#include "basic_dialog.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "external_string.h"
#include "mana_source.h"
#include "music.h"
#include "object_registration.h"
#include "player.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	DATA(0x00a8f0b8)
	t_object_registration<t_adv_move_booster> const k_registration(k_adv_object_movement_booster);
	DATA(0x00a8f0b4)
	t_object_registration<t_adv_pathfinder> const k_pathfinder_registration(k_adv_object_pathfinder);
}

VA(0x00448460, 0x111)
t_adv_move_booster::t_adv_move_booster(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
}

VA(0x00448610, 0x331)
void t_adv_move_booster::show_dialog(t_army* army, int amount, int days, t_level_map_point_2d const& point) const
{
	t_counted_ptr<t_basic_dialog> dialog;

	dialog = new t_basic_dialog(0);

	bool has_effect = army->get_creatures().add_move_bonus(amount, get_type(), days);

	if (has_effect)
	{
		dialog->add_movement(amount / 100);
		dialog->set_text(get_text("initial"), k_justify_center);
	}
	else
		dialog->set_text(get_text("empty"), k_justify_center);
	get_adventure_frame()->update();
	dialog->add_ok_button();
	dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);

	t_sound_cache music = get_music_playing();

	stop_music();
	get_dialog_sound(k_dialog_sound_power_up)->play(get_sound_volume(), false, false);
	dialog->run_modal(false);
	play_music(music);
}

VA(0x00448950, 0x8d)
void t_adv_move_booster::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                          t_adventure_frame* frame)
{
	int amount;
	int days;

	get_bonus(*army, amount, days);

	t_player* player = army->get_owner();

	if (player != 0 && !player->is_computer())
		show_dialog(army, amount, days, point);
	else
		army->get_creatures().add_move_bonus(amount, get_type(), days);
}

VA(0x004489e0, 0x1f4)
std::string t_adv_move_booster::get_balloon_help() const
{
	t_adventure_frame* frame = get_adventure_frame();
	t_army const*      army = frame->get_selected_army();
	std::string        result;

	result = get_name();
	if (army != 0 && army->get_creatures().get_shortest_bonus(get_type()) > 0)
	{
		result += " ";
		result += k_text_no_benefit;
	}
	return result;
}

VA(0x00448be0, 0x80)
void t_adv_move_booster::get_bonus(t_creature_array const& army, int& amount, int& days) const
{
	switch (get_major_subtype())
	{
		case 0:
			amount = 500;
			days = k_days_in_week;
			break;
		case 1:
			amount = 1000;
			days = 1;
			break;
		case 2:
			amount = 750;
			days = 1;
			break;
		case 3:
			amount = 100;
			days = k_days_in_month;
			break;
		default:
			assert(false);
	}
}

VA(0x00448c60, 0xed)
float t_adv_move_booster::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	int amount;
	int days;

	get_bonus(army, amount, days);
	if (days > k_days_in_week)
		days = k_days_in_week;

	bool has_effect = false;
	int  i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() != 0 && !army[i].has_timed_bonus(get_type()))
			has_effect = true;
	}
	if (!has_effect || (move_cost > amount / 2 && days == 1))
		return 0;

	float value = army.ai_value();
	int   max_movement = army.get_max_movement();
	float weight = days / 14.0f;

	weight *= 0.3f;
	return weight * (static_cast<float>(amount) / max_movement) * value;
}

VA(0x00448d50, 0xc0)
t_adv_pathfinder::t_adv_pathfinder(std::string const& model_name)
	: t_adv_move_booster(model_name)
{
}

// Only a human player's army gets the 200 points of movement: show_dialog adds them.
VA(0x00448ea0, 0xe0)
void t_adv_pathfinder::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction,
                                        t_adventure_frame* frame)
{
	t_creature_array& creatures = army->get_creatures();
	t_stat_type       stat;
	int               i;

	switch (get_major_subtype())
	{
		case 0:
			stat = k_stat_volcanic_mastery;
			break;
		case 1:
			stat = k_stat_snow_mastery;
			break;
		case 2:
			stat = k_stat_sand_mastery;
			break;
		case 3:
			stat = k_stat_rough_mastery;
			break;
		case 4:
			stat = k_stat_swamp_mastery;
			break;
	}
	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack& stack = creatures[i];

		if (stack.get_number() == 0)
			continue;
		stack.add_timed_bonus(stat, 1, get_type(), k_days_in_week);
	}

	t_player* player = army->get_owner();

	if (player != 0 && !player->is_computer())
		show_dialog(army, 200, k_days_in_week, point);
}

VA(0x00448f80, 0x12c)
void t_adv_pathfinder::get_bonus(t_creature_array const& army, int& amount, int& days) const
{
	float cost;

	switch (get_major_subtype())
	{
		case 0:
			cost = army.get_move_cost(k_terrain_volcanic);
			break;
		case 1:
			cost = army.get_move_cost(k_terrain_snow);
			break;
		case 2:
			cost = army.get_move_cost(k_terrain_sand);
			break;
		case 3:
			cost = army.get_move_cost(k_terrain_rough);
			break;
		case 4:
			cost = army.get_move_cost(k_terrain_swamp);
			break;
		default:
			cost = 0;
			break;
	}

	float steps_in_a_day = army.get_max_movement() / cost;
	int   steps = army.get_map()->get_ai().get_rough_coverage() * steps_in_a_day; // on such terrain

	if (steps < 2)
		steps = 2;
	amount = (cost - 100) * steps;
	days = k_days_in_week;
}
