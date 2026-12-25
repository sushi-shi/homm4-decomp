#include "precompiled.h"

#include "mine.h"

#include "adv_object_model.h"
#include "adv_object_type.h"
#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "adventure_sounds.h"
#include "ai_value.h"
#include "army.h"
#include "army_info_window.h"
#include "basic_dialog.h"
#include "combat_context_adv_object.h"
#include "combat_result.h"
#include "format_string.h"
#include "hero_keyword_replacer.h"
#include "material_names.h"
#include "material_values.h"
#include "object_registration.h"
#include "player.h"
#include "replace_keywords.h"
#include "run_combat.h"
#include "script_context.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "va.h"

namespace
{
	t_object_registration<t_mine>     k_mine_registration(k_adv_object_mine);
	t_object_registration<t_adv_vein> k_vein_registration(k_adv_object_vein);

	int const k_version = 5;

	DATA(0x0098cbb8)
	int const k_production[k_material_count] = { 1000, 2, 2, 1, 1, 1, 1 };

	// What a mine or a vein counts for the full length of the income bars in the thieves' guild.
	int const k_gold_income = 1000;
	int const k_material_income = 500;

	DATA(0x00a7382c)
	static char const* k_model_names[k_material_count] = { "mine.gold",   "mine.sawmill",        "mine.ore pit", "mine.crystal",
		                                                   "mine.sulfur", "mine.alchemists lab", "mine.gem" };
	DATA(0x00a73848)
	static char const* k_right_model_names[k_material_count] = { "mine.gold R",    "mine.sawmill R", "mine.ore pit R",
		                                                         "mine.crystal R", "mine.sulfur R",  "mine.alchemists lab R",
		                                                         "mine.gem R" };
}

VA(0x0079c250, 0xc)
int get_mine_production(int material)
{
	assert(material >= 0 && material < k_material_count);
	return k_production[material];
}

VA(0x0079c260, 0xf5)
t_mine::t_mine(std::string const& model_name)
	: t_ownable_garrisonable_adv_object(model_name)
{
}

static char const* get_model_name(t_material material, t_two_way_facing facing)
{
	if (facing == k_facing_right)
		return k_right_model_names[material];
	return k_model_names[material];
}

VA(0x0079c540, 0x197)
t_mine::t_mine(t_material material, t_two_way_facing facing)
	: t_ownable_garrisonable_adv_object(::get_model_name(material, facing))
{
}

int t_mine::get_production(t_material material) const
{
	return get_mine_production(material);
}

VA(0x0079c6e0, 0xd)
int t_mine::get_production() const
{
	return get_production(get_material());
}

VA(0x0079c6f0, 0xa8)
void t_mine::set_owner(int player_number)
{
	if (player_number == get_owner_number())
		return;
	if (get_map() != 0)
	{
		if (get_owner_number() >= 0)
			get_owner()->remove(this);
		t_ownable_garrisonable_adv_object::set_owner(player_number);
		if (get_owner_number() >= 0)
			get_owner()->add(this);
	}
	else
		t_ownable_garrisonable_adv_object::set_owner(player_number);
}

VA(0x0079c7a0, 0x4c)
void t_mine::process_new_day()
{
	t_ownable_garrisonable_adv_object::process_new_day();
	if (get_owner_number() < 0)
		return;
	get_owner()->gain(get_material(), get_production());
}

VA(0x0079c7f0, 0x5fe)
void t_mine::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	if (army->is_boat())
		return;

	t_hero_keyword_replacer replacer;

	replacer.add_keyword("%object_name", get_name());

	t_hero_keyword_replacer guards_replacer;

	guards_replacer.add_creatures(*this, false);
	m_guards_text = guards_replacer("%the_creatures");

	int  owner_number = army->get_owner_number();
	bool is_human = owner_number >= 0 && !army->get_owner()->is_computer();

	if (is_human)
		get_adventure_sound(k_adventure_sound_flag_mine)->play(get_sound_volume(), false, false);

	bool is_enemy = !same_team(army->get_owner(), get_owner());

	if (is_enemy)
	{
		if (is_alive())
		{
			if (is_human)
			{
				replacer.add_creatures(*this, true);

				t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(frame);
				std::string                   text = replacer(get_text("initial_guarded"));

				dialog->set_text(text, k_justify_center);
				dialog->add_creatures(*this, true);
				dialog->add_cancel_button();
				dialog->add_ok_button();
				dialog->set_title(get_name());
				dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);
				if (dialog->run_modal(false) == 0)
					return;
			}
			execute_script(k_garrison_event_attacked, army);

			t_counted_ptr<t_combat_context> context;

			context = new t_combat_context_adv_object(army, this, point, 0, this);
			run_combat(*context, false, false);
			return;
		}
		if (army->get_living_hero_count() != 0)
			execute_script(k_garrison_event_captured, army);
	}
	visit(army, frame, false);
}

VA(0x0079cdf0, 0x133)
void t_mine::on_combat_end(t_army* army, t_combat_result result, t_creature_array* losses, t_adventure_frame* frame)
{
	t_counted_ptr<t_adventure_map> map = get_map();

	if (defender_lost(result))
		set_can_remove_garrison(true);
	if (attacker_lost(result))
	{
		execute_script(k_garrison_event_defended, army);
		return;
	}
	if (army->get_living_hero_count() != 0)
	{
		execute_script(k_garrison_event_captured, army);
		if (map->is_game_over())
			return;
	}
	visit(army, frame, true);
}

// Dead in retail (never used): the caller still asks for the owner of the mine, who is the new one by then, and for the
// owner of the army, but nothing is done with them.
//
// Evidence: retail code. At 0x0079d6b7 to 0x0079d6f0, where the message to the player is skipped, visit() calls get_owner()
// of the army (after a test for 0), get_owner() of the mine and get_map(), last argument first, and drops all three
// results; no call follows. The name of the function is ours.
static inline void report_capture(t_adventure_map* map, t_player* mine_owner, t_player* army_owner)
{
}

VA(0x0079cf30, 0x843)
void t_mine::visit(t_army* army, t_adventure_frame* frame, bool after_combat)
{
	t_counted_ptr<t_adventure_map> map = get_map();
	bool                           has_hero = army->get_living_hero_count() != 0;

	if (has_hero)
	{
		execute_script(k_garrison_event_visited, army);
		if (map->is_game_over())
			return;
	}

	bool is_enemy = !same_team(army->get_owner(), get_owner());
	int  owner_number = army->get_owner_number();

	if (is_enemy)
	{
		if (!has_hero)
		{
			if (army->is_local_human())
				ok_dialog(get_text("no_heroes"), true, "", false);
			return;
		}
		if (!empty())
			place_gravestone();
		set_owner(owner_number);
		if (owner_number == -1 || army->get_owner()->is_computer())
		{
			report_capture(get_map(), get_owner(), army == 0 ? 0 : army->get_owner());
			return;
		}

		std::string title = get_name();
		std::string material_text;

		material_text = format_string("%i %s", get_production(), get_material_name(get_material()).c_str());

		std::string             text;
		t_hero_keyword_replacer replacer;

		replacer.add_keyword("%object_name", get_name());
		replacer.add_keyword("%material", material_text);
		replacer.add_keyword("%the_creatures", m_guards_text);

		text = replacer(get_text(after_combat ? "defeat" : "initial"));

		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(frame);

		dialog->set_text(text, k_justify_center);
		dialog->set_title(get_name());
		dialog->add_ok_button();
		dialog->add_material(get_material(), get_production(), true, true);
		dialog->open(get_dialog_bottom(army->get_position()), true, k_align_bottom, false);
		dialog->run_modal(false);
	}
	else
	{
		if (army->get_owner()->is_computer())
			return;
		run_garrison_dialog(army);
	}
}

VA(0x0079d780, 0x30)
void t_mine::left_double_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	if (m_map->get_local_player_number() != get_owner_number())
		return;
	run_garrison_dialog(0);
}

t_bitmap_cursor const& t_mine::get_cursor(t_adventure_map_window const& window, t_army const* army) const
{
	if (same_team(army->get_owner(), get_owner()))
		return window.get_activate_cursor();
	if (empty())
		return window.get_activate_cursor();
	return window.get_attack_cursor();
}

VA(0x0079d7b0, 0x41)
void t_mine::right_click(t_mouse_event const& event, t_adventure_frame* frame)
{
	if (empty())
		t_stationary_adventure_object::right_click(event, frame);
	else
		run_army_info_window(this, frame);
}

VA(0x0079d800, 0x38)
void t_mine::destroy()
{
	if (get_owner_number() >= 0)
		get_owner()->remove(this);
	t_ownable_garrisonable_adv_object::destroy();
}

VA(0x0079d840, 0x61)
void t_mine::place(t_adventure_map& map, t_adv_map_point const& point)
{
	int income;

	t_ownable_garrisonable_adv_object::place(map, point);
	if (get_owner_number() >= 0)
		get_owner()->add(this);
	if (get_material() == k_gold)
		income = k_gold_income;
	else
		income = k_material_income;
	map.add_to_total_income(income);
}

VA(0x0079d8b0, 0x3d)
void t_mine::initialize(t_adventure_map& map)
{
	t_ownable_garrisonable_adv_object::initialize(map);
	if (get_owner_number() >= 0)
		get_owner()->add(this);
}

int t_mine::get_version() const
{
	return k_version;
}

VA(0x0079d8f0, 0x2e)
bool t_mine::read(std::streambuf& stream, t_qualified_adv_object_type const& type, int version)
{
	// From 5 on the part of the base class has a version of its own.
	if (version < 5)
		return read_version(stream, type, version);
	return t_ownable_garrisonable_adv_object::read(stream, type);
}

VA(0x0079d920, 0xd)
void t_mine::read_postplacement(t_adventure_map& map)
{
	t_ownable_garrisonable_adv_object::read_postplacement(map);
}

VA(0x0079d930, 0xce)
float t_mine::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();

	if (same_team(get_owner(), player))
		return 0.0f;
	if (army.get_living_hero_count() == 0)
		return 0.0f;

	return player->get_material_value(get_material()) * get_mine_production(get_material())
	       * ai.scale_for_aggression(army.get_owner(), get_owner()) * k_ai_mine_value_multiplier;
}

VA(0x0079da00, 0x66)
float t_mine::ai_activation_value_drop(t_creature_array const& army) const
{
	if (army.get_owner() == get_owner())
		return 0.0f;
	return value_lost_in_combat(&army, this, true);
}

VA(0x0079da70, 0x194)
t_adv_vein::t_adv_vein(std::string const& model_name)
	: t_stationary_adventure_object(model_name)
{
	m_material = static_cast<t_material>(get_major_subtype());
	switch (m_material)
	{
		case k_gold:
			m_cost[k_gold] = 15000;
			m_cost[k_wood] = 20;
			m_cost[k_ore] = 20;
			break;
		case k_wood:
		case k_ore:
			m_cost[k_gold] = 2500;
			break;
		case k_crystal:
		case k_sulfur:
		case k_gems:
			m_cost[k_gold] = 4000;
			m_cost[k_wood] = 10;
			break;
		case k_mercury:
			m_cost[k_gold] = 5000;
			break;
	}
}

VA(0x0079dca0, 0x8f8)
void t_adv_vein::activate_trigger(t_army* army, t_adv_map_point const& point, t_direction direction, t_adventure_frame* frame)
{
	t_player*                     player = army->get_owner();
	t_material_array              missing;
	t_adv_map_point               position;
	std::string                   unused_text;
	t_counted_ptr<t_basic_dialog> dialog;
	std::string                   text;

	if (player == 0)
		return;

	bool             is_human = !player->is_computer();
	t_two_way_facing facing = static_cast<t_two_way_facing>(get_minor_subtype());

	if (is_human)
	{
		dialog = new t_basic_dialog(0);
		missing = player->get_funds();
		if (missing < m_cost)
		{
			for (int i = 0; i < k_material_count; i++)
			{
				if (missing[i] > m_cost[i])
					missing[i] = 0;
				else
					missing[i] = m_cost[i] - missing[i];
			}
			text = get_text("insufficient.materials");
			text = replace_keywords(text, missing);
			dialog->set_text(text, k_justify_center);
			dialog->add_ok_button();
			dialog->add_materials(missing, false);
			dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);
			dialog->run_modal(false);
			return;
		}
		text = get_text("Initial");
		text = replace_keywords(text, "%material_name", get_material_name(m_material));
		dialog->set_text(text, k_justify_center);
		dialog->add_materials(m_cost, false);
		dialog->add_cancel_button();
		dialog->add_ok_button();
		dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);
		if (dialog->run_modal(false) == 0)
			return;
	}
	else
	{
		t_material_array const& funds = player->ai_get_discretionary_funds();

		if (funds < m_cost)
			return;
		player->ai_set_discretionary_funds(funds - m_cost);
	}
	destroy();

	t_mine* mine = new t_mine(m_material, facing);

	position = get_position();
	player->spend(m_cost);
	frame->update();
	t_adventure_map* map = frame->get_map();

	mine->place(*map, position);
	mine->set_owner(army->get_owner_number());
	if (is_human)
	{
		text = get_text("paid");
		dialog = new t_basic_dialog(0);
		dialog->set_text(text, k_justify_center);
		dialog->add_ok_button();
		dialog->open(get_dialog_bottom(point), true, k_align_bottom, false);
		dialog->run_modal(false);
	}
}

VA(0x0079e5a0, 0xba)
float t_adv_vein::ai_value(t_adventure_ai const& ai, t_creature_array const& army, int move_cost) const
{
	t_player* player = army.get_owner();

	if (player->ai_get_discretionary_funds() < m_cost)
		return 0.0f;

	t_material_array cost = player->get_material_values() * m_cost;
	int              production = get_mine_production(m_material);

	return player->get_material_value(m_material) * k_ai_mine_value_multiplier * production - cost.get_sum();
}

VA(0x0079e660, 0x31)
void t_adv_vein::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_stationary_adventure_object::place(map, point);
	int income;

	if (m_material == k_gold)
		income = k_gold_income;
	else
		income = k_material_income;
	map.add_to_total_income(income);
}
