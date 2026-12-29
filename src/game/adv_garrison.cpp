#include "precompiled.h"

#include "adv_garrison.h"

#include "adv_object_type.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "ai_army_data_cache.h"
#include "army.h"
#include "army_info_window.h"
#include "combat_context_adv_object.h"
#include "combat_result.h"
#include "hero.h"
#include "object_registration.h"
#include "path_search_type.h"
#include "player.h"
#include "run_combat.h"
#include "script_context.h"
#include "script_targeting.h"
#include "town_image_level.h"

namespace
{
	t_object_registration<t_adv_garrison> g_garrison_registration(k_adv_object_garrison);
}

static int const k_version_with_base_version = 6; // the part of the base class has a version of its own
static int const k_version = k_version_with_base_version;

int t_adv_garrison::get_version() const
{
	return k_version;
}

VA(0x004423a0, 0x39)
bool t_adv_garrison::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	if (version < 1)
		return true;
	if (version < k_version_with_base_version)
		return read_version(stream, type, version - 1);
	return t_ownable_garrisonable_adv_object::read(stream, type);
}

VA(0x004423e0, 0xd)
bool t_adv_garrison::write(std::streambuf& stream) const
{
	return t_ownable_garrisonable_adv_object::write(stream);
}

VA(0x004423f0, 0x320)
void t_adv_garrison::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	if (army->is_boat())
		return;

	bool is_enemy = !same_team(army->get_owner(), get_owner());

	if (is_enemy)
	{
		t_counted_ptr<t_adventure_map> map = get_map();

		execute_script(k_garrison_event_begin_combat, army);
		if (map->is_game_over())
			return;
		if (is_alive())
		{
			t_counted_ptr<t_combat_context> context;

			context = new t_combat_context_adv_object(army, this, point, NULL, this);
			run_combat(*context, false, false);
			return;
		}
		execute_script(k_garrison_event_lose_combat, army);
		if (map->is_game_over())
			return;

		t_creature_array* creatures;
		t_player*         army_owner;

		if (army != NULL)
			army_owner = army->get_owner();
		else
			army_owner = NULL;
		if (army != NULL)
			creatures = &army->get_creatures();
		else
			creatures = NULL;

		t_script_context_hero context(map.get(), NULL, creatures, army_owner, &get_garrison(), get_owner(), NULL);

		execute_hero_script(k_hero_event_win_combat, context, NULL);
		if (map->is_game_over())
			return;
		if (!empty())
			place_gravestone();
	}
	visit(army, frame);
}

VA(0x00442710, 0x147)
void t_adv_garrison::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_map> map = get_map();

	if (defender_lost(result))
		set_can_remove_garrison(true);
	if (attacker_lost(result))
	{
		execute_script(k_garrison_event_win_combat, army);
		return;
	}
	execute_script(k_garrison_event_lose_combat, army);
	if (map->is_game_over())
		return;
	if (!empty())
		place_gravestone();
	set_owner(army->get_owner_number());
}

VA(0x00442860, 0x17e)
void t_adv_garrison::visit(t_army* army, t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_map> map = get_map();

	execute_script(k_garrison_event_entered, army);
	if (map->is_game_over())
		return;
	if (!same_team(army->get_owner(), get_owner()))
		set_owner(army->get_owner_number());
	if (army->get_owner() == NULL || army->get_owner()->is_computer())
		return;
	run_garrison_dialog(army);
}

t_town_image_level t_adv_garrison::get_castle_level() const
{
	return k_town_image_citadel;
}

VA(0x004429e0, 0x7e)
t_bitmap_cursor const& t_adv_garrison::get_cursor(t_adventure_map_window const& window, t_army const* army) const
{
	if (same_team(army->get_owner(), get_owner()))
		return window.get_activate_cursor();
	if (empty())
		return window.get_activate_cursor();
	return window.get_attack_cursor();
}

void t_adv_garrison::left_double_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	if (m_map->get_local_player_number() != get_owner_number())
		return;
	run_garrison_dialog(NULL);
}

VA(0x00442a60, 0x2b)
void t_adv_garrison::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	run_army_info_window(this, frame);
}

VA(0x00442a90, 0x9f)
bool t_adv_garrison::blocks_army(t_creature_array const& army, t_path_search_type search_type) const
{
	if (search_type != k_path_search_visible && search_type != k_path_search_open && search_type != k_path_search_move
	    && search_type != k_path_search_caravan)
		return false;
	if (empty())
		return false;
	return !same_team(army.get_owner(), get_owner());
}

VA(0x00442b30, 0x109)
bool t_adv_garrison::is_triggered_by(t_creature_array const& army) const
{
	if (!same_team(army.get_owner(), get_owner()) && !empty())
		return true;

	t_army const* moving_army = army.get_army();

	if (moving_army == NULL)
		return true;

	t_adv_map_point destination = moving_army->get_destination();

	if (destination.column < 0)
		return true;

	t_adv_map_point point;

	if (!get_trigger_cell(point))
		return true;
	return destination == point;
}

float t_adv_garrison::ai_activation_value_drop(t_creature_array const& army) const
{
	if (same_team(get_owner(), army.get_owner()) || empty())
		return 0.0f;
	return value_lost_in_combat(&army, this, true);
}

VA(0x00442c40, 0xd6)
float t_adv_garrison::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	float scale = ai.scale_for_combat_aggression(army.get_owner(), get_owner());

	if (scale == 0.0f)
		return 0.0f;

	float value = value_of_combat(&army, &get_garrison()) * scale;

	if (!same_team(army.get_owner(), get_owner()) && value >= 0.0f)
		value += 5000.0f;
	return value + m_ai_data_cache->get_bounty();
}
