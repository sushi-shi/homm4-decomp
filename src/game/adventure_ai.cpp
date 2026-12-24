#include "precompiled.h"

#include "adventure_ai.h"

#include <algorithm>
#include <bitset>
#include <functional>
#include <iostream>
#include <limits>
#include <math.h>

#include "adv_dwelling.h"
#include "adv_shipyard.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "ai_town_data_cache.h"
#include "alignment_relationship.h"
#include "army.h"
#include "army_array.h"
#include "army_mover.h"
#include "basic_dialog.h"
#include "building_traits.h"
#include "caravan.h"
#include "combat_escape_data.h"
#include "creature.h"
#include "creature_purchaser.h"
#include "creature_traits.h"
#include "external_string.h"
#include "footprint.h"
#include "format_string.h"
#include "game_application.h"
#include "handler.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "keyword_replacer.h"
#include "options.h"
#include "override_input_handler.h"
#include "ownable_garrisonable_adv_object.h"
#include "owned_ptr.h"
#include "pathfinding_subject.h"
#include "player.h"
#include "player_color.h"
#include "production_option.h"
#include "profile.h"
#include "progress_bar.h"
#include "random.h"
#include "shared_ptr.h"
#include "simple_dialog.h"
#include "simulated_combat.h"
#include "spell_properties.h"
#include "static_vector.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "town.h"
#include "town_list.h"
#include "windows_game.h"

#include "va.h"

// Evidence: the constants stand in this order in the executable, and so do the functions that set the others up. The names
// are ours.
namespace
{

double const k_pi = 3.14159265358979323846;

float const k_forbidden_value = -500000.0f; // is not used any more
float const k_value_scale = 100.0f;         // the value of a place is that for each part of a day's move
float const k_unexplored_value = 10000.0f;
float const k_c04 = 0.5f;
float const k_c08 = 1.0f;
float const k_old_target_bonus = 1000.0f;
float const k_hero_bonus = 2000.0f; // what hiring a hero is worth beside the value of the hero
float const k_attacker_effectiveness = 0.85f; // in the simulated combats of which a human player is a part
float const k_defender_effectiveness = 1.15f;

DATA(0x00a981fc)
float const k_forbidden_limit = k_forbidden_value * 0.5f;
DATA(0x00a981f8)
int const k_unlimited_movement = std::numeric_limits<int>::max();
DATA(0x00a981f0)
double const k_half_pi = k_pi * 0.5;
DATA(0x00a981e8)
double const k_quarter_pi = k_pi * 0.25;
DATA(0x00a981e0)
double const k_three_quarters_pi = k_pi * 0.75;
DATA(0x00a981d8)
double const k_two_pi = k_pi * 2;
DATA(0x00a981d0)
double const k_wander_angle = k_pi * 0.49f;

// Of the directions, from the first row on.
DATA(0x00a98208)
double const k_direction_angles[] = { k_pi,          k_three_quarters_pi, k_half_pi, k_quarter_pi, 0, -k_quarter_pi, -k_half_pi,
	                                  -k_three_quarters_pi, -k_pi };

int const k_caravan_movement = 3000; // of a caravan in a day

int const k_first_dwelling = k_building_dwelling_1;
int const k_last_dwelling = k_building_dwelling_8;

bool is_fixed_army(t_creature_array const& army)
{
	return army.get_patrol_radius() != -1 || army.get_importance() != 0;
}

void apply_locks(t_creature_array const& army, std::bitset<t_creature_array::k_size>& locks)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() != 0)
			locks.set(i);
	}
}

} // namespace

// Computers fight better on their own; against neutral armies it depends on the difficulty how well a player does.
// VA(0x00479000, 0x180): only the second half calls it
static void set_combat_effectiveness(t_simulated_combat& combat, t_creature_array const& attacker,
                                     t_creature_array const& defender)
{
	t_player* attacking_player = attacker.get_owner();
	t_player* defending_player = defender.get_owner();
	bool      attacker_is_human =
		attacking_player != 0 && !attacking_player->is_computer() && !attacking_player->is_eliminated();
	bool defender_is_human =
		defending_player != 0 && !defending_player->is_computer() && !defending_player->is_eliminated();
	t_adventure_map* map = attacker.get_map();

	if (attacker_is_human || defender_is_human || attacking_player == 0 && defending_player == 0
	    || attacking_player != 0 && defending_player != 0)
	{
		combat.set_effectiveness(false, k_attacker_effectiveness);
		combat.set_effectiveness(true, k_defender_effectiveness);
		return;
	}

	float effectiveness = 0;

	switch (map->get_player_difficulty())
	{
		case k_difficulty_novice:
			effectiveness = 1.0f;
			break;
		case k_difficulty_intermediate:
			effectiveness = 1.3f;
			break;
		case k_difficulty_advanced:
			effectiveness = 1.37f;
			break;
		case k_difficulty_champion:
			effectiveness = 1.44f;
			break;
		case k_difficulty_heroic:
			effectiveness = 1.5f;
			break;
	}
	if (attacking_player == 0)
	{
		combat.set_effectiveness(false, 1);
		combat.set_effectiveness(true, effectiveness);
	}
	else
	{
		combat.set_effectiveness(true, 1);
		combat.set_effectiveness(false, effectiveness);
	}
}

namespace
{

DATA(0x00a981b8)
t_external_string const k_next_player("next_player.misc");

int count_heroes(t_creature_array const* army)
{
	int result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if ((*army)[i].get_const_hero() != 0)
			result++;
	}
	return result;
}

// The cell in front of the object, from where an army enters it.
VA(0x004795b0, 0x153)
bool get_adjacent_space(t_adventure_map& map, t_adventure_object const* object, t_adv_map_point& point)
{
	if (!object->get_trigger_cell(point))
		return false;

	static t_map_point_2d const* offsets = get_direction_offsets();
	bool                         is_land = map.is_land(point);

	for (int i = 0; i < k_direction_count; i++)
	{
		t_adv_map_point neighbor = point + offsets[i];

		if (!map.is_valid(neighbor))
			continue;
		if (map.is_land(neighbor) != is_land)
			continue;
		if (map.get_trigger_object(neighbor, opposite((t_direction)i), 0) != 0)
		{
			point = neighbor;
			return true;
		}
	}
	return false;
}

} // namespace

// The next player must not see what the one before had.
class t_player_info_hider
{
public:
	t_player_info_hider(t_adventure_frame& frame)
		: m_is_hiding(true), m_frame(frame)
	{
		m_frame.hide_player_info();
	}
	~t_player_info_hider()
	{
		if (m_is_hiding)
			m_frame.show_player_info();
	}

private:
	bool               m_is_hiding;
	t_adventure_frame& m_frame;
};

VA(0x00479710, 0x279)
void request_player(t_adventure_map& map, t_player const* player, bool always)
{
	if (!always)
	{
		if (!map.is_hotseat() || !player->is_local() || player->is_computer())
			return;
	}

	int number = map.get_player_number(player->get_color());

	if (!always && number == map.get_local_player_number())
		return;

	t_adventure_frame*  frame = map.get_map_window()->get_frame();
	t_player_info_hider hider(*frame);

	frame->select_army(0);
	frame->select_town(0, true);
	map.clear_path();
	map.clear_selection();
	ok_dialog(replace_keywords(k_next_player, "%player_name", player->get_name()), true, "", false);
	map.set_local_player(number);
	frame->update();
}

// Looks for the ways to an object: it stands there like an army that can go everywhere.
class t_value_pathfinding_subject : public t_creature_array
{
public:
	t_value_pathfinding_subject(t_adventure_map* map, t_adventure_object const* object, int owner_number)
		: m_map(map), m_object(object), m_owner_number(owner_number)
	{
	}

	virtual t_adventure_map* get_map() const;
	virtual int              get_movement(bool at_sea) const;
	virtual int              get_max_movement(bool at_sea) const;
	virtual int              get_owner_number() const;
	virtual t_adv_map_point  get_position() const;

private:
	t_adventure_map*          m_map;
	t_adventure_object const* m_object;
	int                       m_owner_number;
};

VA(0x004799d0, 0x4)
t_adventure_map* t_value_pathfinding_subject::get_map() const
{
	return m_map;
}

VA(0x004799e0, 0x8)
int t_value_pathfinding_subject::get_movement(bool at_sea) const
{
	return k_unlimited_movement;
}

VA(0x004799f0, 0x8)
int t_value_pathfinding_subject::get_max_movement(bool at_sea) const
{
	return k_unlimited_movement;
}

int t_value_pathfinding_subject::get_owner_number() const
{
	return m_owner_number;
}

VA(0x00479a00, 0x20)
t_adv_map_point t_value_pathfinding_subject::get_position() const
{
	return m_object->get_position();
}

// Finds the best discount that an army of its owner beside the town, or its garrison, has for hiring.
class t_recruitment_discount_scanner
{
public:
	t_recruitment_discount_scanner(t_town const& town)
		: m_map(town.get_map()), m_town(town)
	{
		t_adv_map_point point;

		m_discount = town.get_garrison().get_recruitment_discount();
		town.scan_adjacent_spaces(bound_handler(*this, &t_recruitment_discount_scanner::scan), point);
	}

	int get_discount() const // in percent
	{
		return m_discount;
	}

private:
	void scan(t_adv_map_point const& point, t_adv_map_point const& town_point, bool& stop);

	int              m_discount;
	t_adventure_map* m_map;
	t_town const&    m_town;
};

// Moves an army of the computer player, who can change its mind on the way.
class t_ai_army_mover : public t_army_mover
{
public:
	t_ai_army_mover(t_adventure_map_window* window, t_army* army, t_adventure_ai* ai,
	                t_adventure_path_finder const* path_finder, bool can_change)
		: t_army_mover(window, army, true, path_finder), m_can_change(can_change), m_ai(ai)
	{
	}

protected:
	virtual void on_starting_new_square();

	bool            m_can_change;
	t_adventure_ai* m_ai;
};

VA(0x00479a50, 0x1a3)
void t_ai_army_mover::on_starting_new_square()
{
	PROFILE_BLOCK("t_ai_army_mover::on_starting_new_square()", 430);

	if (m_can_change && m_ai->consider_alternate_destinations(true))
		end_move();
}

// Shows how far the turn of the computer player is.
class t_ai_progress_bar : public t_basic_dialog
{
public:
	t_ai_progress_bar(t_window* parent, char const* bar_name, char const* text);

	t_progress_handler* get_handler()
	{
		return m_bar;
	}

private:
	t_progress_bar* m_bar;
};

VA(0x00479c10, 0x18e)
t_ai_progress_bar::t_ai_progress_bar(t_window* parent, char const* bar_name, char const* text)
	: t_basic_dialog(parent)
{
	m_bar = new t_progress_bar(t_screen_point(0, 0), this, bar_name);
	add_display_window(m_bar, text);

	t_screen_rect rect = get_parent()->get_client_rect();

	open(t_screen_point(rect.right, rect.bottom), rect, true, k_align_center, false);
	move(t_screen_point((rect.width() - get_width()) / 2, rect.height() - get_height()));
}

VA(0x0047a2d0, 0x42)
int get_map_index(t_adventure_map& map, t_adv_map_point const& point)
{
	return ((map.get_num_levels() * point.on_bridge + point.level) * map.get_size() + point.row) * map.get_size() + point.column;
}

VA(0x0047a320, 0x91)
t_ai_army::t_ai_army(t_adventure_map* map, t_player* player)
	: m_map(map), m_player(player)
{
}

VA(0x0047a400, 0x8)
t_adventure_ai const* t_ai_army::get_ai() const
{
	return &m_map->get_ai();
}

t_adventure_map* t_ai_army::get_map() const
{
	return m_map;
}

VA(0x0047a410, 0x21)
int t_ai_army::get_owner_number() const
{
	if (m_map == 0 || m_player == 0)
		return -1;
	return m_map->get_player_number(m_player->get_color());
}

// An army that a town could send out.
struct t_creation_info
{
	t_creation_info(t_counted_ptr<t_town> new_town);

	void cache_garrison(float new_value);

	t_counted_ptr<t_town>              town;
	t_shared_ptr<t_creature_purchaser> purchaser;
	t_shared_ptr<t_creature_array>     army;
	float                              value; // of its best destination
};

// Hires for the garrison what it can, but does not pay yet.
VA(0x0047a440, 0x1f1)
t_creation_info::t_creation_info(t_counted_ptr<t_town> new_town)
	: town(new_town)
{
	army = new t_ai_army(town->get_map(), new_town->get_owner());
	purchaser = new t_creature_purchaser(*town);
	purchaser->go_shopping(*town, town->get_garrison(), 0, true);
}

// The garrison is as it was before.
inline void t_creation_info::cache_garrison(float new_value)
{
	value = new_value;
	army->swap_creatures(town->get_garrison());
}

struct t_creation_comparison
{
	bool operator()(t_creation_info const& left, t_creation_info const& right) const
	{
		return left.value > right.value;
	}
};

VA(0x0047a640, 0x35e)
t_adventure_ai::t_adventure_ai(t_adventure_map& map)
	: m_army_count(-1), m_unknown_38(-1), m_threat_is_known(false), m_army(0), m_army_data(0), m_current_danger(0),
	  m_is_in_danger(false), m_position_index(-1), m_army_value(0), m_team(-1), m_player(0), m_has_explored(false),
	  m_has_alternate_destination(false), m_hero_count(0), m_land_coverage(0), m_unknown_168(-1), m_last_army(0),
	  m_is_logging(false), m_map(map), m_move_number(0), m_path_finder(map), m_progress_handler(0), m_rough_coverage(0), m_spell_immunity_levels(0)
{
	m_map_size = m_map.get_size();
	m_level_count = m_map.get_num_levels();
	m_cell_count = m_map_size * m_map_size * m_level_count * 2;
	m_ship_cost[k_gold] = 1000;
	m_ship_cost[k_wood] = 10;
	m_danger_map = new t_danger_map;
	if (m_is_logging)
		m_log.open("ai_log.txt");
}

VA(0x0047b4c0, 0x260)
t_adventure_ai::~t_adventure_ai()
{
}

VA(0x0047b720, 0x5d7)
void t_adventure_ai::do_turn(t_adventure_frame* frame)
{
	t_owned_ptr<t_override_input> override_input;

	if (get_enable_auto_play())
		override_input.reset(new t_override_input);
	t_game_application::set_cursor_visible(false);
	m_player = &m_map.get_current_player();
	if (!m_player->is_computer())
		return;

	PROFILE_BLOCK("t_adventure_ai::do_turn()", 595);

	m_team = m_player->get_team();

	t_player_color     color = m_player->get_color();
	t_ai_progress_bar* progress_bar =
		new t_ai_progress_bar(frame, k_player_color_keyword[color], get_player_color_name(color).c_str());

	m_progress_handler = progress_bar->get_handler();
	if (m_is_logging)
	{
		m_log << '<' << get_player_color_name(m_player->get_color()).c_str() << ">\n";
		m_log.flush();
	}
	start_turn();

	t_creature_array*                 army = m_army;
	t_counted_ptr<t_adventure_object> object; // keeps the army alive

	if (army != 0)
		object = army->get_adventure_object();
	while (!m_map.is_game_over() && get_next_army())
	{
		move_current_army();
		m_cache.reset_army();
		m_move_number++;
		if (army != m_army && !m_map.is_game_over())
		{
			m_progress_handler->increment(1);
			army = m_army;
			if (army != 0)
				object = army->get_adventure_object();
		}
	}
	if (m_map.is_game_over())
	{
		t_game_application::set_cursor_visible(true);
		return;
	}
	reinforce_threatened_towns();
	m_player->ai_calculate_reserved_funds(m_map.get_day() + 1);
	consider_building_options();
	consider_caravans();
	clear_shipyards();
	m_cache.reset_player();
	if (m_is_logging)
	{
		m_log << "<**>\n";
		m_log.flush();
	}
	progress_bar->close(true);
	t_game_application::set_cursor_visible(true);
}

VA(0x0047bd10, 0x28e)
void t_adventure_ai::start_turn()
{
	PROFILE_BLOCK("t_adventure_ai::start_turn()", 666);

	m_army_count = 0;
	m_hero_count = 0;
	m_last_army = 0;
	m_has_single_threat = false;
	m_threat_is_known = false;
	m_has_explored = false;
	m_player->ai_start_turn(m_map);
	count_assets();
	m_progress_handler->set_maximum(m_army_count + 1);

	std::list<t_counted_ptr<t_army> >::iterator army_iter = m_map.get_armies_begin();
	std::list<t_counted_ptr<t_army> >::iterator army_end = m_map.get_armies_end();

	while (army_iter != army_end)
	{
		t_counted_ptr<t_army> army = *army_iter++;

		army->get_creatures().ai_start_turn();
	}

	std::list<t_counted_ptr<t_town> >::iterator town_iter = m_map.get_towns_begin();
	std::list<t_counted_ptr<t_town> >::iterator town_end = m_map.get_towns_end();

	while (town_iter != town_end)
	{
		t_counted_ptr<t_town> town = *town_iter++;

		town->get_ai_town_data_cache()->start_turn();
		town->get_garrison().ai_start_turn();
	}

	std::list<t_counted_ptr<t_ownable_garrisonable_adv_object> >::iterator garrison_iter = m_map.get_garrisons_begin();
	std::list<t_counted_ptr<t_ownable_garrisonable_adv_object> >::iterator garrison_end = m_map.get_garrisons_end();

	while (garrison_iter != garrison_end)
		(*garrison_iter++)->ai_start_turn();
	calculate_threat();
	consider_army_creation();
}

VA(0x0047bfb0, 0x1bb)
void t_adventure_ai::count_assets()
{
	t_town_list::iterator town_iter = m_player->get_towns()->begin();
	t_town_list::iterator town_end = m_player->get_towns()->end();

	while (town_iter != town_end)
	{
		t_counted_ptr<t_town> town = *town_iter++;

		if (town->get_garrison().is_alive())
		{
			m_hero_count += count_heroes(town);
			m_army_count++;
		}
	}

	t_army_array::iterator army_iter = m_player->get_armies()->begin();
	t_army_array::iterator army_end = m_player->get_armies()->end();

	while (army_iter != army_end)
	{
		t_counted_ptr<t_army> army = *army_iter++;

		if (!army->is_graveyard())
		{
			m_hero_count += count_heroes(army);
			m_army_count++;
		}
	}
}

// Sends the garrisons out that have somewhere to go.
VA(0x0047c170, 0x3a5)
void t_adventure_ai::consider_army_creation()
{
	if (!can_create_army())
		return;

	t_town_list::iterator      iter = m_player->get_towns()->begin();
	t_town_list::iterator      end = m_player->get_towns()->end();
	std::list<t_creation_info> infos;

	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;
		t_creature_array*     garrison = town;

		if (garrison->empty())
			continue;

		t_adv_map_point point;

		if (!garrison->get_virtual_position(point))
			continue;

		t_creation_info info(town);

		if (town->get_garrison().empty())
			continue;
		set_current_army(garrison, true);

		int             movement = m_army->get_movement();
		t_adv_map_point destination;
		float           value;

		if (m_map.get_day() % 3 == 0 || m_army_count == 0)
			movement = std::numeric_limits<int>::max();
		if (choose_destination(movement, destination, value))
		{
			info.cache_garrison(value);
			infos.insert(std::lower_bound(infos.begin(), infos.end(), info, t_creation_comparison()), info);
		}
		else
			town->get_garrison().clear();
		set_current_army(0, true);
	}

	std::list<t_creation_info>::iterator info_iter = infos.begin();
	std::list<t_creation_info>::iterator info_end = infos.end();

	while (info_iter != info_end)
	{
		if (!can_create_army())
			break;

		t_creation_info& info = *info_iter++;

		if (m_player->ai_get_discretionary_funds() > info.purchaser->get_cost())
		{
			info.town->get_garrison().swap_creatures(*info.army);
			info.purchaser->apply_charges(*info.town);
		}
	}
}

namespace
{

// The most valuable first.
class t_compare_town_value
{
public:
	t_compare_town_value(t_adventure_ai const& ai)
		: m_ai(ai)
	{
	}

	bool operator()(t_counted_ptr<t_town> const& left, t_counted_ptr<t_town> const& right) const
	{
		return m_ai.get_cache().get_ai_value(left) > m_ai.get_cache().get_ai_value(right);
	}

private:
	t_adventure_ai const& m_ai;
};

} // namespace

VA(0x0047c5e0, 0x18c)
void t_adventure_ai::reinforce_threatened_towns()
{
	t_town_list* towns = m_player->get_towns();

	if (towns == 0)
		return;

	std::vector<t_counted_ptr<t_town> > threatened;
	t_town_list::iterator               iter = towns->begin();
	t_town_list::iterator               end = towns->end();

	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;

		if (town->get_ai_town_data_cache()->is_threatened())
			threatened.insert(std::lower_bound(threatened.begin(), threatened.end(), town, t_compare_town_value(*this)),
			                  town);
	}
	iter = threatened.begin();
	end = threatened.end();
	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;

		reinforce_threatened_town(town);
	}
}

VA(0x0047c770, 0xf2)
void t_recruitment_discount_scanner::scan(t_adv_map_point const& point, t_adv_map_point const& town_point, bool& stop)
{
	t_adventure_tile const& tile = m_map->get_adv_tile(point);
	int const*              trigger = tile.triggers_begin(point.on_bridge);
	int const*              end = tile.triggers_end(point.on_bridge);

	for (; trigger != end; trigger++)
	{
		t_army* army = dynamic_cast<t_army*>(&m_map->get_adv_object(*trigger));

		if (army == 0)
			continue;
		if (army->is_boat())
			continue;
		if (m_town.get_owner_number() != army->get_owner_number())
			continue;

		int discount = army->get_creatures().get_recruitment_discount();

		if (discount > m_discount)
			m_discount = discount;
	}
}

// Hires for the garrison until it can stand up to the enemies, the strongest creatures first.
VA(0x0047c870, 0x355)
void t_adventure_ai::reinforce_threatened_town(t_counted_ptr<t_town> town)
{
	t_ai_town_data_cache*        town_data = town->get_ai_town_data_cache();
	std::list<t_creature_array*> threats;
	float                        value_drop;

	town_data->get_threat_list(threats, 0);
	if (threats.empty())
		return;
	if (!town->get_garrison().empty() && survives_combat_series(town, &threats, value_drop))
		return;

	t_recruitment_discount_scanner scanner(*town);
	int                            discount = scanner.get_discount();

	for (int building = k_last_dwelling; building >= k_first_dwelling; building--)
	{
		if (!town->has((t_town_building)building))
			continue;

		t_creature_type creature = get_traits(town->get_town_type(), (t_town_building)building).creature;
		int             population = town->get_population(creature);

		if (population == 0)
			continue;

		t_material_array cost = get_traits(creature).cost;

		if (!town->get_garrison().can_add(creature))
			continue;
		cost[k_gold] = (cost[k_gold] * (100 - discount) + 50) / 100;

		int count = m_player->get_funds() / cost;

		if (count > population)
			count = population;
		town->hire_creatures(creature, count, cost[k_gold]);
		if (survives_combat_series(town, &threats, value_drop))
			break;
	}
	town->get_garrison().get_ai_data_cache()->set_sleeping(true);
	town->update_state();
}

// Finds out which armies can reach a town of the player.
VA(0x0047cbd0, 0x4b4)
void t_adventure_ai::calculate_threat()
{
	t_adventure_path_finder path_finder(m_map); // is not used

	path_finder.set_path_type(k_path_search_14);

	std::list<t_counted_ptr<t_army> >::iterator army_iter = m_map.get_armies_begin();
	std::list<t_counted_ptr<t_army> >::iterator army_end = m_map.get_armies_end();

	while (army_iter != army_end)
	{
		t_counted_ptr<t_army> army = *army_iter++;
		t_player*             owner = army->get_owner();

		if ((t_army*)army == m_army)
			continue;
		if (owner != 0)
		{
			if (owner->get_team() == m_player->get_team())
				continue;
			if (owner->is_eliminated())
				continue;
		}
		if (army->empty())
			continue;
		if (army->is_graveyard())
			continue;
		if (owner == 0 && army->get_patrol_radius() == -1)
			continue;

		std::list<t_adv_map_point> const&          points = m_cache.get_danger_points(&m_map, army);
		std::list<t_adv_map_point>::const_iterator point = points.begin();

		for (; point != points.end(); point++)
		{
			t_adventure_object* object = m_map.get_trigger_object(*point, army);

			if (object == 0)
				continue;

			t_town* town = object->get_town();

			if (town == 0)
				continue;
			if (town->get_owner() != m_player)
				continue;
			town->get_ai_town_data_cache()->inc_threat(town, army);
		}
	}

	t_caravan_set::const_iterator caravan_iter = m_map.get_caravans().begin();
	t_caravan_set::const_iterator caravan_end = m_map.get_caravans().end();

	while (caravan_iter != caravan_end)
	{
		t_counted_ptr<t_caravan> const& caravan = *caravan_iter++;

		if (caravan->get_owner() == m_player)
			continue;

		t_counted_ptr<t_town> town = caravan->get_destination();

		if (town->get_owner() != m_player)
			continue;
		town->get_ai_town_data_cache()->inc_threat(town, caravan);
	}

	t_town_list::iterator town_iter = m_player->get_towns()->begin();
	t_town_list::iterator town_end = m_player->get_towns()->end();

	while (town_iter != town_end)
	{
		t_town*               town = *town_iter++;
		t_ai_town_data_cache* town_data = town->get_ai_town_data_cache();

		if (!town_data->is_threatened())
			continue;

		std::list<t_creature_array*> threats;
		float                        value_drop = 0;

		town_data->get_threat_list(threats, 0);
		survives_combat_series(town, &threats, value_drop);
		town_data->set_value_drop(value_drop);
	}
}

namespace
{

// The weakest army goes first. Returns the army if it can move and is weaker than the best one.
t_creature_array* determine_best_army(t_creature_array& army, t_creature_array* best, float& best_value, bool& is_last)
{
	if (army.get_movement() <= 0)
		return best;
	if (army.get_ai_data_cache()->is_sleeping())
		return best;
	if (best != 0)
		is_last = false;

	float value = army.ai_value();

	if (value < best_value || best == 0)
	{
		best_value = value;
		return &army;
	}
	return best;
}

} // namespace

VA(0x0047d0b0, 0x28f)
bool t_adventure_ai::get_next_army()
{
	t_creature_array* best = 0;
	float             best_value = 0;

	clear_pending_messages();
	m_moving_last_army = true;
	if (m_has_alternate_destination)
		return true;

	t_army_array* armies = m_player->get_armies();

	if (armies != 0)
	{
		t_army_array::iterator iter = armies->begin();
		t_army_array::iterator end = armies->end();

		while (iter != end)
		{
			t_counted_ptr<t_army> army = *iter++;

			if (!army->is_graveyard())
				best = determine_best_army(army->get_creatures(), best, best_value, m_moving_last_army);
		}
	}
	if (can_create_army())
	{
		t_town_list::iterator iter = m_player->get_towns()->begin();
		t_town_list::iterator end = m_player->get_towns()->end();

		while (iter != end)
		{
			t_counted_ptr<t_town> town = *iter++;

			if (town->get_garrison().is_alive() && town->get_virtual_position(m_position))
				best = determine_best_army(town->get_garrison(), best, best_value, m_moving_last_army);
		}
	}
	set_current_army(best, true);
	return best != 0;
}

VA(0x0047d340, 0x369)
void t_adventure_ai::move_current_army()
{
	if (m_has_alternate_destination)
	{
		if (m_is_logging)
			m_log << "Moving to ALT\n";
		attempt_move(m_alternate_destination, false);
		m_has_alternate_destination = false;
		return;
	}
	process_garrisoned_army();
	mark_shipyards();
	if (m_army_data->is_sleeping())
		return;

	int  movement = m_army->get_movement();
	bool searches_all = false;

	if (m_moving_last_army && !m_army_data->has_moved_once() || impending_defeat() || m_is_in_danger)
	{
		movement = std::numeric_limits<int>::max();
		searches_all = true;
	}
	if (m_moving_last_army)
		m_last_army = m_army;

	t_adv_map_point destination;
	float           value;
	bool            found;

	for (int i = 0; i < 5; i++)
	{
		found = choose_destination(movement, destination, value);
		if (found)
			break;
		if (m_army_data->is_sleeping())
			break;
		if (searches_all)
			break;
		if (i > 2 && m_army_data->has_moved_once())
			break;
		movement += m_army->get_max_movement() * 2;
	}
	if (!found)
	{
		if (m_is_logging)
			m_log << "Sleeping NVD\n";
		m_army_data->set_sleeping(true);
		m_army_data->clear_target();
		return;
	}
	if (m_army_data->is_sleeping())
		return;
	if (!m_has_explored && m_map.get_adv_tile(destination).get_visibility(m_team) == k_tile_unexplored)
		m_has_explored = true;
	m_army_data->set_target(destination, value, m_path_finder.get_existing_data(destination).move_cost);

	bool can_change = m_urgent_destinations.empty()
	                  || std::find(m_urgent_destinations.begin(), m_urgent_destinations.end(), destination)
	                         == m_urgent_destinations.end();

	attempt_move(destination, can_change);

	bool has_moved_once = m_army_data->has_moved_once();

	if (m_army->get_position() == m_position && has_moved_once)
		m_army_data->set_sleeping(true);
}

// Before an army leaves a town, it and the garrison take from the town what they can.
VA(0x0047d6e0, 0x2e6)
void t_adventure_ai::process_garrisoned_army()
{
	m_town_is_threatened = false;
	m_has_single_threat = false;
	m_threat = 0;

	t_town* town = m_army->get_town();

	if (town == 0)
		return;
	if (town->get_ai_town_data_cache()->is_threatened())
	{
		m_town_is_threatened = true;
		m_has_single_threat = town->get_ai_town_data_cache()->get_threat_map().size() == 1;
		if (m_has_single_threat)
			m_threat = town->get_ai_town_data_cache()->get_threat_map().begin()->first;
		else
			m_army_data->set_sleeping(true);
	}

	t_adv_map_point point;

	if (town->find_adjacent_space(point, *m_army))
	{
		t_ai_army new_army(town->get_map(), town->get_owner());

		{
			t_creature_purchaser purchaser(*town, town->get_garrison(), &new_army, true, true);

			purchaser.go_shopping(*town, town->get_garrison(), &new_army, false);
		}
		if (!new_army.empty())
		{
			t_counted_ptr<t_army> army = new t_army(&new_army);

			army->set_owner(m_map.get_player_number(m_player->get_color()));
			army->place(m_map, point);
			army->trigger_events();
		}
	}
	else
	{
		t_creature_purchaser purchaser(*town, town->get_garrison(), 0, true, true);

		purchaser.go_shopping(*town, town->get_garrison(), 0, false);
		m_army_data->set_sleeping(true);
	}
}

// A garrison leaves its town, if there is a place in front of it.
VA(0x0047d9f0, 0x1fb)
t_army* t_adventure_ai::get_army()
{
	t_army* army = m_army->get_army();

	if (army != 0)
		return army;
	if (!can_create_army())
		return 0;

	t_adventure_object* object = m_army->get_adventure_object();

	if (object == 0)
		return 0;

	t_adv_map_point point;

	if (!object->find_adjacent_space(point, *m_army))
		return 0;

	t_counted_ptr<t_army> new_army = new t_army(m_army);

	m_army->set_ai_data_cache(new t_ai_army_data_cache);
	new_army->set_owner(m_map.get_player_number(m_player->get_color()));
	new_army->place(m_map, point);
	return new_army;
}

void t_adventure_ai::clear_shipyards()
{
	while (m_shipyard_tiles.size() != 0)
	{
		t_adventure_tile* tile = m_shipyard_tiles.back();

		m_shipyard_tiles.pop_back();
		tile->ai_set_can_build_ship(false, -1);
	}
}

// ---------------------------------------------------------------------------------------------------------------------

// The indices for the danger and for the value of a place. An object that blocks its cell is as dangerous as the cell in
// front of it.
void t_adventure_ai::get_point_indices(t_adv_map_point const& point, int& danger_index, int& value_index)
{
	t_adventure_path_data const& data = m_path_finder.get_existing_data(point);

	if (m_map.is_blocked(point) && m_map.is_trigger(point))
	{
		if (data.step_count == 1)
			danger_index = m_position_index;
		else
			danger_index = get_map_index(m_map, data.previous);
		value_index = get_map_index(m_map, point);
	}
	else
		danger_index = value_index = get_map_index(m_map, point);
}

namespace
{

// A building that one of the towns could build.
struct t_building_option
{
	t_town*         town;
	int             town_index;
	t_town_building building;
	float           value;
};

struct t_compare_option_values
{
	bool operator()(t_building_option const& left, t_building_option const& right)
	{
		return left.value > right.value;
	}
};

// Starts with 0 for every building.
class t_building_value_array : public t_static_vector<float, k_town_building_count>
{
public:
	t_building_value_array()
	{
		for (int i = 0; i < k_town_building_count; i++)
			(*this)[i] = 0;
	}
};

} // namespace

VA(0x004822d0, 0x8c2)
void t_adventure_ai::process_guarding_army(t_army& army)
{
	t_adventure_path_finder    path_finder(m_map);
	std::list<t_adv_map_point> points;

	path_finder.set_army(&army);
	path_finder.set_path_type(k_path_search_13);
	path_finder.seed_position(points, army.get_creatures().get_movement() / 2);

	bool                                 is_attacking = false;
	t_player*                            enemy_player = 0;
	std::list<t_adv_map_point>::iterator iter;

	for (iter = points.begin(); iter != points.end(); iter++)
	{
		t_adv_map_point const&  point = *iter;
		t_adventure_tile const& tile = m_map.get_adv_tile(point);
		int const*              first = tile.triggers_begin(point.on_bridge);
		int const*              trigger = tile.triggers_end(point.on_bridge);

		while (trigger != first)
		{
			t_adventure_object& object = m_map.get_adv_object(*--trigger);

			if (object.get_owner() == 0)
				continue;

			t_army* enemy = object.get_army();

			if (enemy != 0)
			{
				if (enemy->is_boat() && enemy->empty())
					continue;
				if (enemy->is_graveyard())
					continue;
				if (enemy->get_creatures().ai_value() >= army.ai_value() * 2)
					continue;
				if (enemy->get_stealth_level() > army.get_anti_stealth_level())
					continue;

				t_adventure_path path;

				if (!path_finder.get_path(point, path))
					continue;
				is_attacking = true;
				enemy_player = enemy->get_owner();
				army.set_path(path);
				break;
			}
			if (army.get_living_hero_count() == 0)
				continue;

			t_creature_array* garrison = object.get_creature_array();

			if (garrison != 0 && army.get_living_hero_count() != 0 && !garrison->empty()
			    && garrison->ai_value() >= army.ai_value() * 2)
				continue;
			if (path_finder.get_existing_data(point).enemy_near)
				continue;
			if (dynamic_cast<t_owned_adv_object*>(&object) == 0)
				continue;

			t_adventure_path path;

			if (!path_finder.get_path(point, path))
				continue;
			is_attacking = true;
			enemy_player = object.get_owner();
			army.set_path(path);
			break;
		}
	}
	if (!is_attacking)
		return;
	if (enemy_player != 0)
		request_player(m_map, enemy_player, false);

	t_counted_ptr<t_army_mover> mover = new t_army_mover(army.get_map_window(), &army, true, 0);

	while (!mover->is_done())
		process_message();
	path_finder.clear();
	if (m_map.is_game_over() || army.is_graveyard() || army.empty())
		return;

	// Then it goes back to its place.
	t_adventure_path       path;
	t_adv_map_point const& start = army.get_initial_location();

	if (path_finder.get_path(start, path))
	{
		army.set_path(path);

		t_counted_ptr<t_army_mover> back_mover = new t_army_mover(army.get_map_window(), &army, true, 0);

		while (!back_mover->is_done())
			process_message();
	}
	if (army.t_creature_array::get_position() != start)
		army.move(start);
}

VA(0x00482ba0, 0x4)
t_adventure_path const& t_adventure_ai::get_current_path() const
{
	return m_path;
}

VA(0x00482bb0, 0x7)
float t_adventure_ai::get_ship_construction_barrier() const
{
	return m_ship_value;
}

VA(0x00482bc0, 0xc8)
void t_adventure_ai::visit_town(t_town& town, t_creature_array& army)
{
	if (town.get_ai_town_data_cache()->is_threatened())
	{
		reinforce_army(*this, town.get_garrison(), army);
		supplement_army(town, town.get_garrison(), army);
		army.get_ai_data_cache()->set_sleeping(true);
		return;
	}
	reinforce_army(*this, army, town.get_garrison());
	supplement_army(town, army, town.get_garrison());
	if (army.empty() && army.get_army() != 0)
		army.get_army()->destroy();
}

VA(0x00482c90, 0x514)
void t_adventure_ai::consider_building_options()
{
	t_town_list& towns = *m_player->get_towns();
	int          town_count = towns.size();

	if (town_count == 0)
		return;

	t_town_list::iterator           iter = towns.begin();
	t_town_list::iterator           end = towns.end();
	std::vector<t_building_option>  options;
	t_material_values const&        material_values = m_player->get_material_values();
	std::vector<float>              town_values(town_count, 0.0f);
	int                             town_index = -1;

	for (; iter != end; iter++)
	{
		t_counted_ptr<t_town> town = *iter;

		town_index++;
		if (town->has_built())
			continue;

		t_building_value_array costs;
		t_building_value_array values;
		int                    building;

		for (building = 0; building < k_town_building_count; building++)
		{
			// Retail bug: this leaves out only what the town cannot have and yet allows, that is, nothing.
			if (!is_legal(town->get_type(), (t_town_building)building) && town->is_enabled((t_town_building)building))
				continue;

			t_material_array cost = get_traits(town->get_type(), (t_town_building)building).cost;

			costs[building] = material_values.adjust_material_values(cost).get_sum();
			values[building] = get_product_value(town, (t_town_building)building);
			if (town->has((t_town_building)building))
				town_values[town_index] += values[building];
		}

		t_building_value_array own_values = values;

		for (building = 0; building < k_town_building_count; building++)
			ai_distribute_value_to_requirements(town, (t_town_building)building, &own_values[0], &values[0]);
		for (building = 0; building < k_town_building_count; building++)
		{
			if (!is_legal(town->get_type(), (t_town_building)building))
				continue;
			if (town->get_buildings()[building])
				continue;

			t_building_option option;

			option.town = town;
			option.town_index = town_index;
			option.building = (t_town_building)building;
			option.value = values[building] / costs[building];
			options.push_back(option);
		}
	}
	convert_town_values_to_scaling_factors(town_count, town_values);

	int option_count = options.size();

	if (option_count == 0)
		return;

	std::vector<t_building_option> sorted_options;
	int                            i;

	for (i = 0; i < option_count; i++)
	{
		t_building_option& option = options[i];

		option.value *= town_values[option.town_index];
		sorted_options.insert(
			std::lower_bound(sorted_options.begin(), sorted_options.end(), option, t_compare_option_values()), option);
	}

	t_material_array funds = m_player->ai_get_discretionary_funds();

	for (i = 0; i < option_count; i++)
	{
		t_building_option&      option = sorted_options[i];
		t_material_array const& cost = get_traits(option.town->get_type(), option.building).cost;

		if (funds <= cost)
			continue;
		if (option.town->has_built())
			continue;
		if (!option.town->can_build(option.building))
			continue;
		if (!option.town->is_enabled(option.building))
			continue;
		option.town->buy_building(option.building);
		funds -= cost;
	}
	m_player->ai_set_discretionary_funds(funds);
}

// 1 for the town with the least value and 1.5 for the one with the greatest.
VA(0x004831b0, 0x99)
void t_adventure_ai::convert_town_values_to_scaling_factors(int count, std::vector<float>& values)
{
	float maximum = 0;
	float minimum = std::numeric_limits<float>::max();
	int   i;

	for (i = 0; i < count; i++)
	{
		if (values[i] < minimum)
			minimum = values[i];
		if (values[i] > maximum)
			maximum = values[i];
	}

	float range = (maximum - minimum) * 2;

	for (i = 0; i < count; i++)
	{
		if (range == 0)
			values[i] = 1;
		else
			values[i] = (values[i] - minimum) / range + 1;
	}
}

VA(0x00483250, 0x1db)
float t_adventure_ai::get_product_value(t_town* town, t_town_building building)
{
	float result = 0;

	switch (building)
	{
		case k_building_town_hall:
			result = m_player->get_material_value(k_gold) * 1750;
			break;
		case k_building_city_hall:
			result = m_player->get_material_value(k_gold) * 3500;
			// no break
		case k_building_fort:
		case k_building_citadel:
		case k_building_castle:
			result += town->ai_value(true) * 0.01f;
			break;
		case k_building_dwelling_1:
		case k_building_dwelling_2:
		case k_building_dwelling_3:
		case k_building_dwelling_4:
		case k_building_dwelling_5:
		case k_building_dwelling_6:
		case k_building_dwelling_7:
		case k_building_dwelling_8:
		{
			t_creature_type type = get_traits(town->get_type(), building).creature;

			result = t_creature(type, get_traits(type).growth).ai_value();
			break;
		}
		case k_building_treasury:
			// Retail bug: the 1 should be taken from the power.
			result = m_player->get_material_value(k_gold) * pow(1.1, 1.0 / 7.0) - 1.0;
			break;
	}
	return result;
}

VA(0x00483430, 0x162)
bool t_adventure_ai::consider_alternate_destinations(bool enemies_changed)
{
	if (impending_defeat())
		return false;
	if (enemies_changed)
		m_path_finder.clear();
	if (m_danger_map->values[get_map_index(m_map, m_army->get_position())] >= 0.95f)
		return false;

	float value = 0;

	if (!choose_alternate_destination(m_alternate_destination, value))
		return false;
	if (m_army_data->get_target() == m_alternate_destination)
		return false;
	m_has_alternate_destination = true;
	return true;
}

// Returns the number of steps, or -1 if the army should not go there.
// Retail bug: the value is not set.
VA(0x004835a0, 0x1a8)
int t_adventure_ai::calculate_value_of_alt_location(t_adv_map_point const& point, float& value)
{
	t_adventure_object* object = m_map.get_trigger_object(point, m_army);

	if (object != 0 && object->get_creature_array() != 0)
		return -1;

	t_adventure_path_data const& data = m_path_finder.get_existing_data(point);
	int                          danger_index;
	int                          value_index;

	get_point_indices(point, danger_index, value_index);

	float danger = m_danger_map->values[danger_index] + data.danger;

	if (danger >= 0.95f)
		return -1;
	if (data.value - danger * m_army_value < 0)
		return -1;
	return data.step_count;
}

VA(0x00483750, 0x187)
bool t_adventure_ai::choose_alternate_destination(t_adv_map_point& destination, float& value)
{
	std::vector<t_adv_map_point> destinations;

	find_potential_destinations(destinations, std::_cpp_min(m_army->get_movement(), 600), true);
	if (m_army_data->is_sleeping())
		return false;

	int best_step_count = std::numeric_limits<int>::max();
	int count = destinations.size();
	int best = -1;

	value = 0;
	for (int i = 0; i < count; i++)
	{
		float new_value;
		int   step_count = calculate_value_of_alt_location(destinations[i], new_value);

		if (step_count == -1)
			continue;
		if (step_count >= best_step_count)
			continue;
		if (new_value <= 0)
			continue;
		best_step_count = step_count;
		value = new_value;
		best = i;
	}
	if (best == -1 || best_step_count > 3 || value <= 0)
		return false;
	destination = destinations[best];
	return true;
}

VA(0x004838e0, 0x264)
void t_adventure_ai::consider_caravans()
{
	if (!m_player->can_create_army())
		return;
	if (m_map.get_day() % 5 != 0)
		return;
	m_unknown_168 = 0;

	t_town_list&          towns = *m_player->get_towns();
	t_town_list           caravan_towns;
	t_town_list::iterator town_iter = towns.begin();
	t_town_list::iterator town_end = towns.end();

	for (; town_iter != town_end; town_iter++)
	{
		t_counted_ptr<t_town> town = *town_iter;

		if (town->has(k_building_caravan))
			caravan_towns.push_back(town);
	}
	if (caravan_towns.size() == 0)
		return;

	std::list<t_counted_ptr<t_adv_dwelling> >&          dwellings = m_player->get_dwellings();
	std::list<t_counted_ptr<t_adv_dwelling> >::iterator dwelling_iter = dwellings.begin();
	std::list<t_counted_ptr<t_adv_dwelling> >::iterator dwelling_end = dwellings.end();

	while (dwelling_iter != dwelling_end)
	{
		t_counted_ptr<t_adv_dwelling> dwelling = *(dwelling_iter++);

		consider_dwelling_caravan(dwelling, caravan_towns);
	}
	consider_town_caravans(caravan_towns);
}

// Sends the garrisons, with what the towns can hire, to the town next to the army that moved last.
VA(0x00483c40, 0x59e)
void t_adventure_ai::consider_town_caravans(t_town_list& towns)
{
	if (m_last_army == 0)
		return;

	t_ai_army_data_cache* army_data = m_last_army->get_ai_data_cache();
	t_town*               destination = army_data->get_nearest_town();

	if (destination == 0)
		return;

	t_adv_map_point destination_point;

	if (!get_adjacent_space(m_map, destination, destination_point))
		return;

	t_adventure_path_finder path_finder(m_map);
	int                     player_number = m_map.get_player_number(m_player->get_color());
	int                     distance = army_data->get_nearest_town_distance();
	t_town_list::iterator   iter = towns.begin();
	t_town_list::iterator   end = towns.end();
	t_adventure_path        path;

	for (; iter != end; iter++)
	{
		t_counted_ptr<t_town> town = *iter;

		if ((t_town*)town == destination)
			continue;
		if (town->get_ai_town_data_cache()->is_threatened())
			continue;
		if (town->get_garrison().empty())
			continue;

		t_counted_ptr<t_pathfinding_subject> subject = new t_pathfinding_subject(&m_map, player_number, k_caravan_movement);

		if (!start_object_adjacent_pathfind(path_finder, *town, *subject, k_path_search_2,
		                                    bound_handler(*subject, &t_pathfinding_subject::set_position)))
			continue;
		path_finder.get_path(destination_point, path);
		if (path.size() == 0)
			continue;

		int move_cost = path[0].move_cost;

		if (move_cost >= distance * 1.5f)
			continue;

		t_creature_purchaser purchaser(*town);

		purchaser.go_shopping(*town, town->get_garrison(), 0, false);

		int                      days = (distance + k_caravan_movement - 1) / k_caravan_movement;
		t_counted_ptr<t_caravan> caravan =
			new t_caravan(&m_map, m_map.get_day() + days, town, destination, player_number);

		caravan->swap(town->get_garrison());
		m_map.add_caravan(caravan);
		m_player->add(caravan);
		town->update_state();
	}
}

// Sends all creatures of the dwelling that the player can pay to the nearest town.
VA(0x004841f0, 0x613)
void t_adventure_ai::consider_dwelling_caravan(t_counted_ptr<t_adv_dwelling> dwelling, t_town_list& towns)
{
	int                                  player_number = m_map.get_player_number(m_player->get_color());
	t_adventure_path_finder              path_finder(m_map);
	t_counted_ptr<t_pathfinding_subject> subject = new t_pathfinding_subject(&m_map, player_number, k_caravan_movement);

	if (!start_object_adjacent_pathfind(path_finder, *dwelling, *subject, k_path_search_2,
	                                    bound_handler(*subject, &t_pathfinding_subject::set_position)))
		return;

	int                   best_cost = std::numeric_limits<int>::max();
	t_counted_ptr<t_town> best_town;
	t_town_list::iterator iter = towns.begin();
	t_town_list::iterator end = towns.end();

	for (; iter != end; iter++)
	{
		t_counted_ptr<t_town> town = *iter;
		t_adv_map_point       point;

		if (!town->get_trigger_cell(point))
			continue;

		t_adventure_path_data const& data = path_finder.get_data(point);

		if (!data.blocked_by_enemy && data.move_cost < best_cost && data.is_reached)
		{
			best_town = town;
			best_cost = data.move_cost;
		}
	}
	if (best_town == 0)
		return;

	t_creature_traits const& traits = get_traits(dwelling->get_creature_type());
	int                      population = dwelling->get_population();
	t_material_array const&  funds = m_player->ai_get_discretionary_funds();
	int                      count = funds / traits.cost;

	if (count > population)
		count = population;
	if (count <= 0)
		return;

	t_material_array cost = traits.cost * count;

	m_player->spend(cost);
	m_player->ai_set_discretionary_funds(funds - cost);
	dwelling->set_fractional_population(dwelling->get_fractional_population() - count * t_adv_dwelling::k_population_unit);

	int                      days = (best_cost + k_caravan_movement - 1) / k_caravan_movement;
	t_counted_ptr<t_caravan> caravan =
		new t_caravan(&m_map, m_map.get_day() + days, dwelling, best_town, player_number);

	caravan->add(dwelling->get_creature_type(), count, -1);
	m_map.add_caravan(caravan);
	m_player->add(caravan);
}

// Whether the player is about to lose the game, so that no danger counts any more.
VA(0x00484810, 0x7f)
bool t_adventure_ai::impending_defeat() const
{
	int town_count = m_player->get_town_count();

	if (town_count <= 1)
	{
		if (town_count == 0)
		{
			if (m_map.get_standard_victory_condition())
				return true;
		}
		else
		{
			t_ai_town_data_cache* town_data = m_player->get_towns()->front()->get_ai_town_data_cache();

			if (town_data->is_threatened() && town_data->get_value_drop() >= 1.0f)
				return true;
		}
	}
	return m_map.get_victory_team() != -1;
}

VA(0x00484890, 0x4)
bool t_adventure_ai::ignore_pathing_danger() const
{
	return m_is_in_danger;
}

VA(0x004848a0, 0x22d)
void t_adventure_ai::set_current_army(t_creature_array* army, bool build_map)
{
	m_army = army;
	if (army == 0)
	{
		m_army_data = 0;
		m_army_value = 0;
		m_army_object = 0;
		return;
	}
	army->get_virtual_position(m_position);
	m_position_index = get_map_index(m_map, m_position);
	m_army_data = army->get_ai_data_cache();
	m_army_value = army->ai_value();
	m_army_object = army->get_adventure_object();
	if (build_map)
	{
		m_path_finder.clear();
		m_path_finder.set_army(army);
		build_danger_map();
	}
	m_current_danger = m_danger_map->values[m_position_index];
	m_is_in_danger = m_current_danger >= 0.95f;
	if (m_is_logging)
	{
		m_log << format_string("< (%3d,%3d,%3d)-#%d (MPs: %d)>\n", m_position.row, m_position.column, m_position.level,
		                       m_move_number, m_army->get_movement()).c_str();
		m_log.flush();
	}
}

VA(0x00484ad0, 0xe0)
bool t_adventure_ai::can_create_army() const
{
	if (!m_player->can_create_army())
		return false;

	t_army_array* armies = m_player->get_armies();

	if (armies == 0)
		return true;

	int                    count = 0;
	t_army_array::iterator iter = armies->begin();
	t_army_array::iterator end = armies->end();

	for (; iter != end; iter++)
	{
		t_counted_ptr<t_army> army = *iter;

		if (army->get_patrol_type() != k_patrol_radius)
			count++;
	}
	switch (m_map.get_map_size_type())
	{
		case k_map_size_small:
			if (count >= 2)
				return false;
			break;
		case k_map_size_medium:
			if (count >= 3)
				return false;
			break;
		case k_map_size_large:
		case k_map_size_extra_large:
			if (count >= 4)
				return false;
			break;
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------

namespace
{

// The greatest value first.
class t_compare_creature_value
{
public:
	t_compare_creature_value(t_adventure_ai const& ai)
		: m_ai(ai)
	{
	}

	bool operator()(t_counted_ptr<t_creature_stack> const& left, t_counted_ptr<t_creature_stack> const& right) const
	{
		return m_ai.get_cache().get_ai_value(left) > m_ai.get_cache().get_ai_value(right);
	}

private:
	t_adventure_ai const& m_ai;
};

} // namespace

// Divides the creatures of two armies so that the stronger one becomes as strong as it can. It works with copies.
class t_ai_army_builder
{
public:
	// If the first army is preferred, it gets the best creatures even if it is the weaker one.
	t_ai_army_builder(t_adventure_ai const& ai, t_creature_array const& army, t_creature_array const& other,
	                  bool prefers_first);

	void build_armies(t_creature_array& army, t_creature_array& other);
	bool cannot_change() const
	{
		return m_cannot_change;
	}
	bool is_target_stronger() const // the first army gets the best creatures
	{
		return m_is_target_stronger;
	}
	float shuffle_armies(); // returns what the stronger army gains

protected:
	void add_creature(t_creature_stack const& stack);
	void build_initial_armies(t_creature_array const& army, t_creature_array const& other);
	bool find_best_swap(int& weak_index, int& strong_index);
	bool merge_with_existing_data(t_creature_stack const& stack);
	void transfer_armies(t_creature_array const& army, t_creature_array const& other);

private:
	typedef std::vector<t_counted_ptr<t_creature_stack> > t_creature_list;

	t_adventure_ai const&                 m_ai;
	bool                                  m_cannot_change;
	t_creature_list                       m_creatures; // of both armies, the best first
	bool                                  m_prefers_first;
	t_ai_army                             m_strong_army;
	std::bitset<t_creature_array::k_size> m_strong_locks;
	float                                 m_old_value; // of the stronger army
	t_ai_army                             m_weak_army;
	std::bitset<t_creature_array::k_size> m_weak_locks;
	bool                                  m_is_target_stronger;
};

VA(0x00484bb0, 0x1e4)
t_ai_army_builder::t_ai_army_builder(t_adventure_ai const& ai, t_creature_array const& army, t_creature_array const& other,
                                     bool prefers_first)
	: m_ai(ai), m_cannot_change(false), m_prefers_first(prefers_first), m_strong_army(other.get_map(), other.get_owner()),
	  m_weak_army(army.get_map(), army.get_owner())
{
	if (m_prefers_first)
	{
		m_old_value = army.ai_value();
		m_is_target_stronger = true;
	}
	else
	{
		float value = army.ai_value_including_dead();
		float other_value = other.ai_value_including_dead();

		if (value > other_value)
		{
			m_is_target_stronger = true;
			m_old_value = value;
		}
		else
		{
			m_old_value = other_value;
			m_is_target_stronger = false;
		}
	}
	build_initial_armies(army, other);
}

VA(0x00484da0, 0x239)
void t_ai_army_builder::build_initial_armies(t_creature_array const& army, t_creature_array const& other)
{
	m_strong_army.clear();
	m_weak_army.clear();
	if (is_fixed_army(army) || other.is_graveyard())
	{
		if (is_fixed_army(other))
		{
			m_cannot_change = true;
			return;
		}
		transfer_armies(army, other);
		if (m_is_target_stronger)
			apply_locks(m_strong_army, m_strong_locks);
		else
			apply_locks(m_weak_army, m_weak_locks);
		return;
	}
	if (is_fixed_army(other) || army.is_graveyard())
	{
		transfer_armies(army, other);
		if (m_is_target_stronger)
			apply_locks(m_weak_army, m_weak_locks);
		else
			apply_locks(m_strong_army, m_strong_locks);
		return;
	}
	if (army.get_hero_count() + other.get_hero_count() > 2)
	{
		transfer_armies(army, other);
		return;
	}

	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
		add_creature(army[i]);
	for (i = 0; i < t_creature_array::k_size; i++)
		add_creature(other[i]);

	int                       count = m_creatures.size();
	t_creature_list::iterator iter = m_creatures.begin();

	while (count > t_creature_array::k_size)
	{
		count--;
		m_weak_army.swap(*iter++, count - t_creature_array::k_size);
	}
	while (count--)
		m_strong_army.swap(*iter++, count);
}

VA(0x00484fe0, 0x2c7)
void t_ai_army_builder::transfer_armies(t_creature_array const& army, t_creature_array const& other)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_counted_ptr<t_creature_stack> stack;

		if (army[i].get_const_hero() != 0)
			stack = const_cast<t_hero*>(army[i].get_const_hero());
		else
			stack = army[i].clone();

		t_counted_ptr<t_creature_stack> other_stack;

		if (other[i].get_const_hero() != 0)
			other_stack = const_cast<t_hero*>(other[i].get_const_hero());
		else
			other_stack = other[i].clone();
		if (m_is_target_stronger)
		{
			m_strong_army.swap(stack, i);
			m_weak_army.swap(other_stack, i);
		}
		else
		{
			m_strong_army.swap(other_stack, i);
			m_weak_army.swap(stack, i);
		}
		m_strong_army.consolidate();
		m_weak_army.consolidate();
	}
}

VA(0x004852b0, 0x173)
void t_ai_army_builder::add_creature(t_creature_stack const& stack)
{
	if (merge_with_existing_data(stack))
		return;

	t_counted_ptr<t_creature_stack> copy;

	if (stack.get_const_hero() != 0)
		copy = const_cast<t_hero*>(stack.get_const_hero());
	else
		copy = stack.clone();
	m_creatures.insert(std::lower_bound(m_creatures.begin(), m_creatures.end(), copy, t_compare_creature_value(m_ai)), copy);
}

// Adds the creatures to a stack of the same ones. An empty stack needs no place either.
VA(0x00485430, 0x228)
bool t_ai_army_builder::merge_with_existing_data(t_creature_stack const& stack)
{
	if (stack.get_creature_type() == k_creature_none)
		return stack.get_const_hero() == 0;

	t_creature_list::iterator iter = m_creatures.begin();
	t_creature_list::iterator end = m_creatures.end();

	for (; iter != end; iter++)
	{
		t_counted_ptr<t_creature_stack> other = *iter;

		if (other->get_creature_type() == stack.get_creature_type())
		{
			t_creature*       creature = other->get_creature();
			t_creature const* new_creature = stack.get_const_creature();

			if (creature == 0 || new_creature == 0)
				return false;
			creature->add(*new_creature);
			m_creatures.erase(iter);
			m_creatures.insert(
				std::lower_bound(m_creatures.begin(), m_creatures.end(), other, t_compare_creature_value(m_ai)), other);
			return true;
		}
	}
	return false;
}

VA(0x00485660, 0x188)
float t_ai_army_builder::shuffle_armies()
{
	if (m_cannot_change)
		return 0;

	int weak_index;
	int strong_index;

	while (find_best_swap(weak_index, strong_index))
	{
		t_counted_ptr<t_creature_stack> stack = &m_weak_army[weak_index];

		m_strong_army.swap(stack, strong_index);
		m_weak_army.swap(stack, weak_index);
	}
	return m_strong_army.ai_value_including_dead() - m_old_value;
}

// Looks for the two stacks whose exchange helps the stronger army most. An army may not get more than two heroes, nor lose
// its last one; its first hero is worth more than all creatures.
VA(0x004857f0, 0x2e8)
bool t_ai_army_builder::find_best_swap(int& weak_index, int& strong_index)
{
	weak_index = -1;
	strong_index = -1;

	float best_gain = 0;
	float value = m_strong_army.ai_value_including_dead();

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (m_strong_locks[i])
			continue;
		for (int j = 0; j < t_creature_array::k_size; j++)
		{
			// Retail bug: this asks for the place in the other army.
			if (m_weak_locks[i])
				continue;

			int                             old_hero_count = m_strong_army.get_living_hero_count();
			t_counted_ptr<t_creature_stack> stack = &m_weak_army[j];

			m_strong_army.swap(stack, i);

			int new_hero_count = m_strong_army.get_living_hero_count();

			if (old_hero_count < new_hero_count && new_hero_count > 2 || new_hero_count == 0 && old_hero_count != 0)
			{
				m_strong_army.swap(stack, i);
				continue;
			}

			float gain = m_strong_army.ai_value_including_dead() - value;

			if (gain > 0)
			{
				if (weak_index == -1 || gain > best_gain)
				{
					best_gain = gain;
					weak_index = j;
					strong_index = i;
				}
			}
			else if (old_hero_count == 0 && new_hero_count == 1)
			{
				best_gain = std::numeric_limits<float>::max();
				weak_index = j;
				strong_index = i;
			}
			m_strong_army.swap(stack, i);
		}
	}
	return weak_index != -1;
}

VA(0x00485ae0, 0x38)
void t_ai_army_builder::build_armies(t_creature_array& army, t_creature_array& other)
{
	if (m_cannot_change)
		return;
	army.swap_creatures(m_strong_army);
	other.swap_creatures(m_weak_army);
	m_strong_army.clear();
	m_weak_army.clear();
}

// ---------------------------------------------------------------------------------------------------------------------

VA(0x00485b20, 0x147)
t_adv_ai_data_cache::t_adv_ai_data_cache()
{
}

VA(0x00485c70, 0x54)
float t_adv_ai_data_cache::get_ai_value(t_creature_stack const* stack)
{
	typedef std::map<t_creature_stack const*, float> t_value_map;

	std::pair<t_value_map::iterator, bool> result = m_stack_values.insert(t_value_map::value_type(stack, 0));

	if (result.second)
		result.first->second = stack->ai_value();
	return result.first->second;
}

VA(0x00485cd0, 0x2d0)
std::list<t_adv_map_point> const& t_adv_ai_data_cache::get_danger_points(t_adventure_map* map, t_creature_array* army)
{
	typedef std::map<t_creature_array const*, std::list<t_adv_map_point> > t_point_map;

	std::pair<t_point_map::iterator, bool> result =
		m_danger_points.insert(t_point_map::value_type(army, std::list<t_adv_map_point>()));

	if (result.second)
	{
		t_adventure_path_finder path_finder(*map);

		path_finder.set_army(army);
		path_finder.set_path_type(army->get_patrol_type() == k_patrol_radius ? k_path_search_8 : k_path_search_9);

		PROFILE_BLOCK("t_adv_ai_data_cache::get_danger_points() generating points", 3740);

		path_finder.seed_position(result.first->second, army->get_max_movement() + 400);
	}
	return result.first->second;
}

VA(0x00485fb0, 0x555)
std::list<t_adv_map_point> const& t_adv_ai_data_cache::get_value_points(t_adventure_map* map, t_adventure_object const* object,
                                                                        t_player* player)
{
	typedef std::map<t_adventure_object const*, std::list<t_adv_map_point> > t_point_map;

	static t_map_point_2d const* offsets = get_direction_offsets();

	std::pair<t_point_map::iterator, bool> result =
		m_value_points.insert(t_point_map::value_type(object, std::list<t_adv_map_point>()));
	t_adventure_path_point start(t_adv_map_point(-1, -1, -1, false));

	start.blocked_by_enemy = false;
	start.adjusted_move_cost = 0;
	start.barrier = 0;
	start.danger = 0;
	start.move_cost = 0;
	start.unknown_2c = -1;
	start.step_count = 0;
	if (result.second)
	{
		t_value_pathfinding_subject subject(map, object, map->get_player_number(player->get_color()));
		t_adventure_path_finder     path_finder(*map);

		path_finder.set_army(&subject);
		path_finder.set_path_type(k_path_search_15);

		t_footprint const& footprint = object->get_footprint();
		t_map_point_2d     size = footprint.get_size();

		if (size.row == 1 && size.column == 1)
			result.first->second.push_back(object->get_position());
		else
		{
			t_level_map_point_2d origin = map->get_object_pos(object->get_map_id());
			t_adv_map_point      position(origin, false);
			t_adv_map_point      neighbor;
			t_map_point_2d       cell;

			result.first->second.push_back(position);
			for (cell.row = 0; cell.row < size.row; cell.row++)
			{
				for (cell.column = 0; cell.column < size.column; cell.column++)
				{
					if (!footprint.is_trigger_cell(cell))
						continue;
					for (int i = 0; i < k_direction_count; i++)
					{
						neighbor = t_adv_map_point(origin + cell + offsets[i], false);
						if (!map->is_valid(neighbor))
							continue;
						if (!map->is_open(neighbor, subject))
							continue;
						if (map->get_trigger_object(neighbor, opposite((t_direction)i), 0) == 0)
							continue;
						start.unknown_30 = map->is_land(neighbor) ? k_army_path_state_0 : k_army_path_state_2;
						path_finder.push(neighbor, start, 0, 0, 0, k_army_path_state_4);
						result.first->second.push_back(neighbor);
					}
				}
			}
		}
		path_finder.seed_position(result.first->second, k_unlimited_movement);
	}
	return result.first->second;
}

VA(0x00486530, 0x1ca)
float t_adv_ai_data_cache::value_of_creature_swap(t_adventure_ai const& ai, t_creature_array const& left,
                                                  t_creature_array const& right)
{
	std::pair<t_pair_value_map::iterator, bool> result =
		m_swap_values.insert(t_pair_value_map::value_type(t_creature_array_pair(&left, &right), 0));

	if (result.second)
	{
		t_ai_army_builder builder(ai, left, right, false);

		result.first->second = builder.shuffle_armies();
	}
	return result.first->second;
}

VA(0x004867b0, 0x67)
float t_adv_ai_data_cache::value_lost_in_combat(t_creature_array const& attacker, t_creature_array const& defender,
                                                bool at_attacker)
{
	std::pair<t_pair_value_map::iterator, bool> result =
		m_combat_losses.insert(t_pair_value_map::value_type(t_creature_array_pair(&attacker, &defender), 0));

	if (result.second)
		result.first->second = ::value_lost_in_combat(&attacker, &defender, at_attacker);
	return result.first->second;
}

namespace
{

DATA(0x00a4fee0)
int const k_relationship_modifiers[] = { 0, -1, -2, -5 }; // by t_alignment_relationship

} // namespace

// What the mixture of alignments in the army does to the morale of each.
VA(0x00486820, 0x172)
t_int_array<6> const& t_adv_ai_data_cache::get_alignment_modifiers(t_creature_array const* army)
{
	typedef std::map<t_creature_array const*, t_int_array<6> > t_modifier_map;

	std::pair<t_modifier_map::iterator, bool> result =
		m_alignment_modifiers.insert(t_modifier_map::value_type(army, t_int_array<6>()));

	if (!result.second)
		return result.first->second;

	std::bitset<k_town_type_count> alignments;
	bool                           has_undead = false;
	int                            i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];

		if (stack.get_number() == 0)
			continue;
		alignments[stack.get_alignment()] = true;
		if (stack.is_undead())
			has_undead = true;
	}

	t_int_array<6>& modifiers = result.first->second;

	for (i = 0; i < k_town_type_count; i++)
	{
		if (!alignments[i])
			continue;

		int modifier = 1;

		for (int j = 0; j < k_town_type_count; j++)
		{
			if (alignments[j])
				modifier += k_relationship_modifiers[get_alignment_relationship((t_town_type)i, (t_town_type)j)];
		}
		if (has_undead && i != k_town_death)
			modifier -= 2;
		modifiers[i] = modifier;
	}
	return modifiers;
}

VA(0x004869a0, 0x14)
int t_adv_ai_data_cache::get_alignment_modifier(t_creature_array const* army, t_town_type alignment)
{
	return get_alignment_modifiers(army)[alignment];
}

// ---------------------------------------------------------------------------------------------------------------------

// The creatures that the town has for hire. If it can build, the ones of the dwellings that it could build today too.
VA(0x004869c0, 0x3a3)
void get_town_production_options(t_town const* town, std::vector<t_production_option>& options, int discount,
                                 bool use_dwellings, bool can_build)
{
	for (int i = k_building_dwelling_1; i <= k_building_dwelling_8; i++)
	{
		t_town_building building = (t_town_building)i;
		bool            has_building = town->get_buildings()[building];
		bool            must_build;

		if (can_build && !has_building && town->can_build(building) && town->is_enabled(building))
			must_build = true;
		else
		{
			must_build = false;
			if (!use_dwellings || !has_building)
				continue;
		}

		t_building_traits const& traits = get_traits(town->get_town_type(), building);
		t_creature_type          type = traits.creature;
		t_creature_traits const& creature = get_traits(type);
		int                      count;

		if (!has_building)
			count = (creature.growth + 1) / 2;
		else
		{
			count = town->get_population(building - k_building_dwelling_1);
			if (count == 0)
				continue;
		}

		std::vector<t_production_option>::iterator iter =
			std::find_if(options.begin(), options.end(), t_find_production_type(type));

		if (iter == options.end())
		{
			t_production_option option;

			option.type = type;
			option.count = count;
			option.hero = 0;
			option.value = creature.experience;
			option.total_value = option.value * count;
			option.cost = creature.cost;
			option.cost[k_gold] = ((100 - discount) * option.cost[k_gold] + 50) / 100;
			if (must_build)
				option.building_cost = &traits.cost;
			else
				option.building_cost = 0;
			option.building = building;
			options.push_back(option);
		}
		else
		{
			t_production_option& option = *iter;

			option.count += count;
			option.total_value += option.value * count;
		}
	}
}

// Leaves only so many of the options.
// Retail bug: these are the ones with the least value.
VA(0x00486d70, 0x202)
void get_production_options(t_player* player, std::vector<t_production_option>& options, int count)
{
	t_town_list&          towns = *player->get_towns();
	t_town_list::iterator iter = towns.begin();
	t_town_list::iterator end = towns.end();

	while (iter != end)
	{
		t_counted_ptr<t_town>          town = *iter++;
		t_recruitment_discount_scanner scanner(*town);

		get_town_production_options(town, options, scanner.get_discount(), true, false);
	}
	if (options.empty() || count == 0)
		return;
	std::sort(options.begin(), options.end(), t_production_value_order());

	std::vector<t_production_option>::iterator option = options.begin();
	std::vector<t_production_option>::iterator last = options.end();
	int                                        i = 0;

	for (; option != last; option++)
	{
		if (++i > count)
		{
			options.erase(option, last);
			break;
		}
	}
}

VA(0x00486f80, 0x2e7)
bool shuffle_armies(t_adventure_ai const& ai, t_creature_array& left, t_creature_array& right, bool& is_left_stronger,
                    bool destroy_empty)
{
	t_ai_army_builder builder(ai, left, right, false);

	if (builder.cannot_change())
		return false;
	if (builder.shuffle_armies() <= 0)
		return false;
	if (builder.is_target_stronger())
	{
		builder.build_armies(left, right);
		if (destroy_empty && right.empty() && right.get_army() != 0)
			right.get_army()->destroy();
		is_left_stronger = true;
	}
	else
	{
		builder.build_armies(right, left);
		if (destroy_empty && left.empty() && left.get_army() != 0)
			left.get_army()->destroy();
		is_left_stronger = false;
	}
	return true;
}

VA(0x00487270, 0x235)
void reinforce_army(t_adventure_ai const& ai, t_creature_array& army, t_creature_array& other)
{
	t_ai_army_builder builder(ai, army, other, true);

	if (builder.cannot_change())
		return;
	if (builder.shuffle_armies() > 0)
	{
		builder.build_armies(army, other);
		if (other.empty() && other.get_army() != 0 && !other.is_boat())
			other.get_army()->destroy();
	}
}

// ---------------------------------------------------------------------------------------------------------------------

VA(0x004874b0, 0x25a)
t_creature_purchaser::t_creature_purchaser(t_town const& town, t_creature_array const& army, t_creature_array const* other,
                                           bool can_build, bool can_hire_heroes)
	: m_can_hire_heroes(can_hire_heroes), m_original_army(&army), m_original_other(other), m_building(k_building_none),
	  m_hero(0), m_uses_discretionary_funds(false)
{
	t_recruitment_discount_scanner scanner(town);

	m_discount = scanner.get_discount();
	m_has_built = !can_build || town.has_built();
	m_map = town.get_map();
	m_player = town.get_owner();
	m_funds = m_player->get_funds();
	m_army = ai_deep_copy_of_creature_array_minus_hero(army);
	if (other != 0)
		m_other = ai_deep_copy_of_creature_array_minus_hero(*other);
	calculate_town_purchase_options(town);
}

VA(0x00487820, 0x1bc)
t_creature_purchaser::t_creature_purchaser(t_town const& town)
	: m_can_hire_heroes(false), m_original_other(0), m_has_built(true), m_building(k_building_none), m_hero(0),
	  m_uses_discretionary_funds(true)
{
	m_discount = 0;
	m_original_army = &town;
	m_map = town.get_map();
	m_player = town.get_owner();
	m_funds = m_player->ai_get_discretionary_funds();
	m_army = ai_deep_copy_of_creature_array_minus_hero(*m_original_army);
	calculate_town_purchase_options(town);
}

VA(0x004879e0, 0x154)
t_creature_purchaser::t_creature_purchaser(t_adv_dwelling const& dwelling, t_creature_array const& army)
	: m_original_army(&army), m_original_other(0), m_building(k_building_none), m_hero(0), m_uses_discretionary_funds(false)
{
	m_discount = army.get_recruitment_discount();
	m_has_built = true;
	m_map = dwelling.get_map();
	m_player = dwelling.get_owner();
	m_funds = m_player->get_funds();
	m_army = ai_deep_copy_of_creature_array_minus_hero(army);
	calculate_dwelling_purchase_options(dwelling);
}

VA(0x00487b40, 0x1c9)
t_creature_purchaser::~t_creature_purchaser()
{
	if (m_map != 0)
	{
		int count = m_default_heroes.size();

		for (int i = 0; i < count; i++)
			m_map->free_hero_usage(m_default_heroes[i].biography_id, m_default_heroes[i].portrait_id);
	}
}

VA(0x00487d10, 0x77)
void t_creature_purchaser::calculate_town_purchase_options(t_town const& town)
{
	m_options.clear();
	get_town_production_options(&town, m_options, m_discount, true, !m_has_built);
	if (m_can_hire_heroes)
		calculate_tavern_options(town);
}
