#include "precompiled.h"

// Evidence: the headers of the library stand in front of the own header. So the exact link has to
// move four parts of the object, and nine with the own header first.
#include <algorithm>
#include <bitset>
#include <functional>
#include <limits>
#include <math.h>
// Evidence: its inline constructors ask for members of basic_ostream and
// basic_streambuf that stand early in Complete. The debug build has them late, so this header came
// after it.
#include <strstream>

#include "adventure_ai.h"
#include "adv_dwelling.h"
#include "adv_shipyard.h"
#include "adventure_frame.h"
// Evidence: in the debug build its class stands behind adventure_frame.h and in
// front of adventure_map.h.
#include "player_info_hider.h"
#include "adventure_map.h"
#include "adventure_map_window.h"
#include "ai_army_data_cache.h"
#include "ai_town_data_cache.h"
#include "ai_value.h"
#include "alignment_relationship.h"
#include "army.h"
#include "army_array.h"
#include "army_mover.h"
#include "basic_dialog.h"
#include "building_traits.h"
#include "caravan.h"
#include "combat_escape_data.h"
#include "combat_side.h"
#include "creature_array_wrapper.h"
#include "creature.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "external_string.h"
#include "footprint.h"
#include "format_string.h"
#include "game_application.h"
#include "handler.h"
#include "hero.h"
#include "hero_class_properties.h"
#include "main_window.h"
#include "options.h"
#include "override_input_handler.h"
#include "ownable_garrisonable_adv_object.h"
#include "owned_ptr.h"
#include "patrol_radius.h"
#include "player.h"
#include "player_color.h"
#include "production_option.h"
#include "profile.h"
#include "progress_bar.h"
#include "random.h"
#include "random_monster_experience.h"
#include "replace_keywords.h"
#include "shared_ptr.h"
#include "simple_dialog.h"
#include "simulated_combat.h"
#include "spell_properties.h"
#include "spell_set.h"
#include "static_vector.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "town.h"
#include "town_list.h"

// Evidence: the constants stand in this order in the executable, and so do the functions that set
// the others up. The names are ours.
namespace
{

float const k_forbidden_value = -500000.0f; // Dead in retail (never used)
float const k_value_scale = 100.0f;         // the value of a place is that for each part of a day's move
float const k_first_unexplored_value = 10000.0f; // of the cells that the player has not seen, for the first army that goes there
float const k_next_unexplored_value = 0.5f;
float const k_safe_value = 1.0f; // of a cell where no enemy comes
float const k_old_target_bonus = 1000.0f;
float const k_hero_bonus = 2000.0f; // what hiring a hero is worth beside the value of the hero
// In all simulated combats but those of a computer player against a neutral army the
// defender has the advantage.
float const k_attacker_effectiveness = 0.85f;
float const k_defender_effectiveness = 1.15f;

}

// Dead in retail (never used).
DATA_AT(0x00a981fc)
static float const k_forbidden_limit = k_forbidden_value / 2.0f;
DATA_AT(0x00a981f8)
static int const k_unlimited_movement = std::numeric_limits<int>::max();
DATA_AT(0x00a981f0)
static double const k_half_pi = k_pi / 2.0;
DATA_AT(0x00a981e8)
static double const k_quarter_pi = k_pi / 4.0;
DATA_AT(0x00a981e0)
static double const k_three_quarters_pi = k_pi * 0.75;
DATA_AT(0x00a981d8)
static double const k_two_pi = k_pi * 2;
DATA_AT(0x00a981d0)
static double const k_wander_angle = k_pi * 0.49f;

// The angle of each direction as offset_to_direction measures it: 0 is southwest on the screen, and
// it grows by way of the south. Nothing reads the last one, which is the first direction again.
DATA_AT(0x00a98208)
static double const k_direction_angles[] = { k_pi,          k_three_quarters_pi, k_half_pi, k_quarter_pi, 0, -k_quarter_pi, -k_half_pi,
	                                         -k_three_quarters_pi, -k_pi };

namespace
{

bool is_fixed_army(t_creature_array const& army)
{
	return army.get_patrol_radius() != k_unlimited_patrol_radius || army.get_importance() != k_ai_importance_normal;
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

// A computer player does more damage to neutral armies the higher the difficulty is. In all other
// combats, also in those of two computer players, the defender has the advantage.
VA(0x00479000, 0x180)
void set_combat_effectiveness(t_simulated_combat& combat, t_creature_array const& attacker,
                              t_creature_array const& defender)
{
	t_player*        attacking_player = attacker.get_owner();
	t_player*        defending_player = defender.get_owner();
	bool             attacker_is_human =
		attacking_player != NULL && !attacking_player->is_computer() && !attacking_player->is_eliminated();
	bool             defender_is_human =
		defending_player != NULL && !defending_player->is_computer() && !defending_player->is_eliminated();
	t_adventure_map* map = attacker.get_map();

	if (!attacker_is_human && !defender_is_human
	    && ((attacking_player == NULL && defending_player != NULL) || (attacking_player != NULL && defending_player == NULL)))
	{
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
		case k_difficulty_expert:
			effectiveness = 1.44f;
			break;
		case k_difficulty_champion:
			effectiveness = 1.5f;
			break;
		}
		if (attacking_player == NULL)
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
	else
	{
		combat.set_effectiveness(false, k_attacker_effectiveness);
		combat.set_effectiveness(true, k_defender_effectiveness);
	}
}

namespace
{

// Dead in retail (never reached): only swap_artifacts calls it. Takes the artifacts from the stack,
// but would leave every second one of the backpack, because it counts on while they move up.
void build_artifact_list(t_creature_stack& stack, t_artifact_list& artifacts)
{
	int count = stack.get_backpack_count();

	for (int i = 0; i < count; i++)
	{
		artifacts.push_back(stack.get_backpack_slot(i));
		stack.remove_backpack(i);
	}

	t_hero* hero = stack.get_hero();

	if (hero == NULL)
		return;
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		t_artifact const& artifact = hero->get_artifact(slot);

		if (artifact.get_icon() != k_artifact_none)
		{
			artifacts.push_back(artifact);
			hero->remove(slot);
		}
	}
}

// An army that belongs to nobody attacks if it is more than half as strong.
bool should_neutral_army_attack(t_creature_array const& army, t_creature_array const& enemy)
{
	return army.ai_value() * 2 > enemy.ai_value();
}

DATA_AT(0x00a981b8)
t_external_string const k_next_player("next_player.misc");

// The direction from a cell to another one, and its angle.
//
// The numbers of the directions as they lie on the screen, each with its angle in parts of pi:
//
//                  7 north -3/4
//      6 northwest -1/2        0 northeast 1
//     5 west -1/4                   1 east 3/4
//      4 southwest 0           2 southeast 1/2
//                  3 south 1/4
int offset_to_direction(int row_offset, int column_offset, double& angle)
{
	double whole;

	angle = atan2(column_offset, row_offset);

	double eighths = (angle + k_pi) / k_two_pi * k_direction_count;
	double fraction = modf(eighths, &whole);
	int    result = static_cast<int>(whole);

	if (fraction > 0.5)
		result++;
	result = k_direction_count - result;
	if (result == k_direction_count)
		result = 0;
	return result;
}

int count_heroes(t_creature_array const* army)
{
	int result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_const_hero();

		if (hero != NULL)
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

	for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
	{
		t_adv_map_point neighbor = point + offsets[direction];

		if (map.is_valid(neighbor) && map.is_land(neighbor) == is_land
		    && map.get_trigger_object(neighbor, t_direction((direction - 4) & 7), NULL) != NULL)
		{
			point = neighbor;
			return true;
		}
	}
	return false;
}

} // namespace

// Retail bug: update() only draws anew what the windows hold. The gold, the materials and the lists
// of towns and armies stay those of the player before until the next turn of a human; see
// t_adventure_frame::show_local_player().
VA(0x00479710, 0x279)
void request_player(t_adventure_map& map, t_player const* player, bool always)
{
	assert(player != NULL);

	if (!always)
	{
		if (!map.is_hotseat() || !player->is_local() || player->is_computer())
			return;
	}

	int number = map.get_player_number(player->get_color());

	if (!always && number == map.get_local_player_number())
		return;
	// Evidence: the debug build has an assertion of this length here, with three calls and room for
	// the jump of &&. The words are ours, after the calls of the next statement.
	assert(map.get_map_window() != NULL && map.get_map_window()->get_frame() != NULL);

	t_adventure_frame*  frame = map.get_map_window()->get_frame();
	t_player_info_hider hider(*frame);

	frame->select_army(NULL);
	frame->select_town(NULL, true);
	map.clear_path();
	map.clear_selection();
	ok_dialog(replace_keywords(k_next_player, "%player_name", player->get_name()));
	map.set_local_player(number);
	frame->update();
}

// Looks for the ways to an object: it stands there like an army that can go everywhere.
class t_value_pathfinding_subject : public t_creature_array
{
public:
	t_value_pathfinding_subject(t_adventure_map* map, t_adventure_object const* object, int owner_number);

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

t_value_pathfinding_subject::t_value_pathfinding_subject(t_adventure_map* map, t_adventure_object const* object, int owner_number)
	: m_map(map), m_object(object), m_owner_number(owner_number)
{
}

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

// Moves an army of the computer player, who can change its mind on the way.
class t_ai_army_mover : public t_army_mover
{
public:
	t_ai_army_mover(t_adventure_map_window* window, t_army* army, t_adventure_ai* ai,
	                t_adventure_path_finder const* path_finder, bool can_change);

protected:
	virtual void on_starting_new_square();

	bool            m_can_change;
	t_adventure_ai* m_ai;
}; // SIZE(t_ai_army_mover, 0x10c)

t_ai_army_mover::t_ai_army_mover(t_adventure_map_window* window, t_army* army, t_adventure_ai* ai,
                                 t_adventure_path_finder const* path_finder, bool can_change)
	: t_army_mover(window, army, true, path_finder), m_can_change(can_change), m_ai(ai)
{
}

VA(0x00479a50, 0x1a3)
void t_ai_army_mover::on_starting_new_square()
{
#line 430
	PROFILE_BLOCK("t_ai_army_mover::on_starting_new_square()");

	if (m_can_change && m_ai->consider_alternate_destinations(true))
		end_move();
}

// Shows how far the turn of the computer player is.
class t_ai_progress_bar : public t_basic_dialog
{
public:
	t_ai_progress_bar(t_window* parent, char const* bar_name, char const* text);

	t_progress_handler* get_handler();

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

	t_screen_point point(rect.width(), rect.height());

	open(point, rect, true, k_align_center, false);
	point.x = (rect.width() - get_width()) / 2;
	point.y = rect.height() - get_height();
	move(point);
}

t_progress_handler* t_ai_progress_bar::get_handler()
{
	return m_bar;
}

// The cells of a map with n rows and columns, each part row by row, if the map has two levels:
//
//      0            n * n        2 * n * n     3 * n * n     4 * n * n
//     +-------------+-------------+-------------+-------------+
//     |   level 0   |   level 1   |   level 0   |   level 1   |
//     +-------------+-------------+-------------+-------------+
//              the ground                  on bridges
VA(0x0047a2d0, 0x42)
int get_map_index(t_adventure_map& map, t_adv_map_point const& point)
{
	return ((point.on_bridge * map.get_num_levels() + point.level) * map.get_size() + point.row) * map.get_size() + point.column;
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
	if (m_map == NULL || m_player == NULL)
		return k_no_player_number;
	return m_map->get_player_number(m_player->get_color());
}

// An army that a town could send out.
struct t_creation_info
{
	t_creation_info(t_counted_ptr<t_town> new_town);
	t_creation_info(t_creation_info const& other);

	void cache_garrison(float new_value);

	t_counted_ptr<t_town>              town;
	t_shared_ptr<t_creature_purchaser> purchaser;
	t_shared_ptr<t_creature_array>     army;
	float                              value; // of its best destination
}; // SIZE(t_creation_info, 0x20)

t_creation_info::t_creation_info(t_creation_info const& other)
{
	town = other.town;
	value = other.value;
	purchaser = other.purchaser;
	army = other.army;
}

// Hires for the garrison what it can, but does not pay yet.
VA(0x0047a440, 0x1f1)
t_creation_info::t_creation_info(t_counted_ptr<t_town> new_town)
	: town(new_town)
{
	army = new t_ai_army(town->get_map(), new_town->get_owner());
	purchaser = new t_creature_purchaser(*town);
	purchaser->go_shopping(*town, town->get_garrison(), NULL, true);
}

// The garrison is as it was before.
void t_creation_info::cache_garrison(float new_value)
{
	army->swap_creatures(town->get_garrison());
	value = new_value;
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
	: m_army_count(-1), m_buildable_mage_guild_level(-1), m_bounties_are_counted(false), m_current_army(NULL), m_current_army_data(NULL),
	  m_current_danger(0), m_ignore_pathing_danger(false), m_current_position_index(-1), m_current_army_value(0), m_current_team(k_no_team), m_current_player(NULL),
	  m_has_explored(false), m_has_alternate_destination(false), m_mover(NULL), m_hero_count(0), m_land_coverage(0),
	  m_unknown_168(-1), m_last_army(NULL), m_logging(false), m_map(map), m_move_number(0), m_path_finder(map),
	  m_progress_handler(NULL), m_rough_coverage(0), m_spell_immunity_levels(0)
{
	m_map_size = m_map.get_size();
	m_level_count = m_map.get_num_levels();
	m_map_cell_count = m_map_size * m_map_size * m_level_count * 2;
	m_boat_cost[k_gold] = k_ship_gold_cost;
	m_boat_cost[k_wood] = k_ship_wood_cost;
	m_danger_map = new t_danger_map;
	if (m_logging)
		m_log.open("ai_log.txt");
}

VA(0x0047b4c0, 0x260)
t_adventure_ai::~t_adventure_ai()
{
}

// A switch of the developers, off in the game: shows the map while a computer player moves.
//
// Evidence: that there is a constant that is false is proven, see do_turn. The name is ours.
static bool const k_shows_computer_turns = false;

// FLAGGED FOR CLEANUP (accepted for 100%): what the two blocks under k_shows_computer_turns call.
// That the blocks are there, how many calls they have and what the calls look like is proven; which
// functions they call is not. docs/cleanup/levers.md has all that is known.
//
// Evidence: behind each flush of the log the debug build tests a constant that is false and keeps
// the code, four calls behind the first and one behind the second. In front of the calls stand 7,
// 12, 8, 40 and 7 bytes. Ours have the places of the first, second, third and fifth, and the window
// is the new local that the places in front ask for. The fourth is left out: no function is known,
// and with it the block is too dear in Complete.
//
// Evidence: the first and the fifth take one local variable. Of the functions of 2002 that frame
// and progress_bar have, only set_team_view makes sense at both places. The local that fits is
// `color`, although the function takes a team.
//
// Evidence: the blocks are as old as version 1.0, where the marks of do_turn and start_turn lie 68
// lines apart, and Complete has three lines more in front of the first return. The Mac version has
// nothing at these places. No object with a destructor is built there, for the exception table has
// no state without an action, and functions that are empty in the release are out: beside five
// copies of them no cost gives the calls of the original.
VA(0x0047b720, 0x5d7)
void t_adventure_ai::do_turn(t_adventure_frame* frame)
{
	t_owned_ptr<t_override_input> override_input;

	if (get_enable_auto_play())
		override_input.reset(new t_override_input);
	t_game_application::set_cursor_visible(false);
	m_current_player = &m_map.get_current_player();
	if (!m_current_player->is_computer())
		return;

#line 595
	PROFILE_BLOCK("t_adventure_ai::do_turn()");

	m_current_team = m_current_player->get_team();

	t_player_color     color = m_current_player->get_color();
	t_ai_progress_bar* progress_bar =
		new t_ai_progress_bar(frame, k_player_color_keyword[color], get_player_color_name(color).c_str());

	m_progress_handler = progress_bar->get_handler();
	if (m_logging)
	{
		m_log << '<' << get_player_color_name(m_current_player->get_color()) << ">\n";
		m_log.flush();
	}
	if (k_shows_computer_turns)
	{
		frame->set_team_view(color);

		t_adventure_map_window* window = m_map.get_map_window();

		window->set_visible(true);
	}
	start_turn();

	t_creature_array*                 army = m_current_army;
	t_counted_ptr<t_adventure_object> object; // keeps the army alive

	if (army != NULL)
		object = army->get_adventure_object();
	while (!m_map.is_game_over() && get_next_army())
	{
		move_current_army();
		m_data_cache.reset_army();
		m_move_number++;
		if (army != m_current_army && !m_map.is_game_over())
		{
			m_progress_handler->increment(1);
			army = m_current_army;
			if (army != NULL)
				object = army->get_adventure_object();
		}
	}
	if (m_map.is_game_over())
	{
		t_game_application::set_cursor_visible(true);
		return;
	}
	end_turn();
	if (m_logging)
	{
		m_log << "<**>\n";
		m_log.flush();
	}
	if (k_shows_computer_turns)
		frame->set_team_view(color);
	progress_bar->close();
	t_game_application::set_cursor_visible(true);
}

VA(0x0047bd10, 0x28e)
void t_adventure_ai::start_turn()
{
#line 666
	PROFILE_BLOCK("t_adventure_ai::start_turn()");

	m_army_count = 0;
	m_hero_count = 0;
	m_last_army = NULL;
	m_has_single_threat = false;
	m_bounties_are_counted = false;
	m_has_explored = false;
	m_current_player->ai_start_turn(m_map);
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
		(*garrison_iter++)->get_garrison().ai_start_turn();
	calculate_threat();
	consider_army_creation();
}

VA(0x0047bfb0, 0x1bb)
void t_adventure_ai::count_assets()
{
	t_town_list*          towns = m_current_player->get_towns();
	t_town_list::iterator town_iter = towns->begin();
	t_town_list::iterator town_end = towns->end();

	while (town_iter != town_end)
	{
		t_counted_ptr<t_town> town = *town_iter++;

		if (town->is_alive())
		{
			m_hero_count += count_heroes(&town->get_garrison());
			m_army_count++;
		}
	}

	t_army_array*          armies = m_current_player->get_armies();
	t_army_array::iterator army_iter = armies->begin();
	t_army_array::iterator army_end = armies->end();

	while (army_iter != army_end)
	{
		t_counted_ptr<t_army> army = *army_iter++;

		if (!army->is_graveyard())
		{
			m_hero_count += count_heroes(&army->get_creatures());
			m_army_count++;
		}
	}
}

// Hires new armies in the towns that have no garrison, if they would have somewhere to go.
// The best one comes first.
VA(0x0047c170, 0x3a5)
void t_adventure_ai::consider_army_creation()
{
	if (!can_create_army())
		return;

	t_town_list*               towns = m_current_player->get_towns();
	t_town_list::iterator      iter = towns->begin();
	t_town_list::iterator      end = towns->end();
	std::list<t_creation_info> infos;

	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;
		t_creature_array&     garrison = town->get_garrison();

		if (!garrison.empty())
			continue;

		t_adv_map_point point;

		if (!garrison.get_virtual_position(point))
			continue;

		t_creation_info info(town);

		if (town->get_garrison().empty())
			continue;
		set_current_army(&garrison, true);

		int             movement = m_current_army->get_movement();
		t_adv_map_point destination;
		float           value;

		if (m_map.get_day() % 3 == 0 || m_army_count == 0)
			movement = std::numeric_limits<int>::max();
		if (choose_destination(movement, destination, value))
		{
			info.cache_garrison(value);

			std::list<t_creation_info>::iterator position =
				std::lower_bound(infos.begin(), infos.end(), info, t_creation_comparison());

			infos.insert(position, info);
		}
		else
			town->get_garrison().clear();
		set_current_army(NULL, true);
	}

	std::list<t_creation_info>::iterator info_iter = infos.begin();
	std::list<t_creation_info>::iterator info_end = infos.end();

	while (info_iter != info_end && can_create_army())
	{
		t_creation_info& info = *info_iter++;

		// Retail bug: no army is made if there is just as much as the cost of one material,
		// even if both are zero.
		if (m_current_player->ai_get_discretionary_funds() > info.purchaser->get_cost())
		{
			info.town->get_garrison().swap_creatures(*info.army);
			info.purchaser->apply_charges(*info.town);
		}
	}
}

void t_adventure_ai::end_turn()
{
	reinforce_threatened_towns();
	m_current_player->ai_calculate_reserved_funds(m_map.get_day() + 1);
	consider_building_options();
	consider_caravans();
	clear_shipyards();
	m_data_cache.reset_player();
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
	t_town_list* towns = m_current_player->get_towns();

	if (towns == NULL)
		return;

	t_town_list::iterator               iter = towns->begin();
	t_town_list::iterator               end = towns->end();
	std::vector<t_counted_ptr<t_town> > threatened;

	iter = towns->begin();
	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;
		t_ai_town_data_cache* town_data = town->get_ai_town_data_cache();

		if (town_data->is_threatened())
		{
			std::vector<t_counted_ptr<t_town> >::iterator position =
				std::lower_bound(threatened.begin(), threatened.end(), town, t_compare_town_value(*this));

			threatened.insert(position, town);
		}
	}
	iter = threatened.begin();
	end = threatened.end();
	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;

		reinforce_threatened_town(town);
	}
}

namespace
{

// Finds the best discount that an army of its owner beside the town, or its
// garrison, has for hiring.
class t_recruitment_discount_scanner
{
public:
	t_recruitment_discount_scanner(t_town const& town)
		: m_map(town.get_map()), m_town(town)
	{
		m_discount = town.get_recruitment_discount();

		t_adv_map_point point;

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

} // namespace

VA(0x0047c770, 0xf2)
void t_recruitment_discount_scanner::scan(t_adv_map_point const& point, t_adv_map_point const& town_point, bool& stop)
{
	t_adventure_tile const& tile = m_map->get_adv_tile(point);
	int const*              trigger = tile.triggers_begin(point.on_bridge);
	int const*              end = tile.triggers_end(point.on_bridge);

	for (; trigger != end; trigger++)
	{
		t_army* army = dynamic_cast<t_army*>(&m_map->get_adv_object(*trigger));

		if (army == NULL)
			continue;
		if (army->is_boat())
			continue;
		if (army->get_owner_number() != m_town.get_owner_number())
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

	town_data->get_threat_list(threats, NULL);
	if (threats.empty())
		return;
	if (!town->empty() && survives_combat_series(&town->get_garrison(), &threats, value_drop))
		return;

	t_recruitment_discount_scanner scanner(*town);
	int                            discount = scanner.get_discount();

	for (t_town_building building = k_building_dwelling_8; building >= k_building_dwelling_1; enum_decr(building))
	{
		if (town->has(building))
		{
			t_creature_type creature = get_traits(town->get_type(), building).creature;
			int             population = town->get_population(creature);

			if (population != 0)
			{
				t_creature_traits const& traits = get_traits(creature);
				t_material_array         cost = traits.cost;

				if (!town->can_add(creature))
					continue;
				cost[k_gold] = (cost[k_gold] * (100 - discount) + 50) / 100;

				int count = m_current_player->get_funds() / cost;

				if (count > population)
					count = population;
				town->hire_creatures(creature, count, cost[k_gold]);
				if (survives_combat_series(&town->get_garrison(), &threats, value_drop))
					break;
			}
		}
	}
	town->get_garrison().get_ai_data_cache()->set_sleeping(true);
	town->update_state();
}

// Finds out which armies can reach a town of the player.
VA(0x0047cbd0, 0x4b4)
void t_adventure_ai::calculate_threat()
{
	std::vector<t_counted_ptr<t_player> > const& players = m_map.get_players(); // Dead in retail (never used)
	int                                          count = players.size();        // Dead in retail (never used)
	t_adventure_path_finder                      finder(m_map);                 // Dead in retail (never used)

	finder.set_path_type(k_path_search_unknown_14);

	std::list<t_counted_ptr<t_army> >::iterator army_iter = m_map.get_armies_begin();
	std::list<t_counted_ptr<t_army> >::iterator army_end = m_map.get_armies_end();

	while (army_iter != army_end)
	{
		t_counted_ptr<t_army> army = *army_iter++;
		t_player*             owner = army->get_owner();

		// Retail bug: the last condition is never true, because it compares the kind of the
		// patrol and not its radius.
		if (army.get() == m_current_army
		    || (owner != NULL && (owner->get_team() == m_current_player->get_team() || owner->is_eliminated()))
		    || army->empty() || army->is_graveyard()
		    || (owner == NULL && army->get_patrol_type() == k_unlimited_patrol_radius))
			continue;

		std::list<t_adv_map_point> const& points = get_cache().get_danger_points(&m_map, army);

		for (std::list<t_adv_map_point>::const_iterator iter = points.begin(); iter != points.end(); ++iter)
		{
			t_adv_map_point const& point = *iter;
			t_adventure_object*    object = m_map.get_trigger_object(point, army);

			if (object == NULL)
				continue;

			t_town* town = object->get_town();

			if (town != NULL && town->get_owner() == m_current_player)
				town->get_ai_town_data_cache()->inc_threat(town, army);
		}
	}

	t_caravan_set&          caravans = m_map.get_caravans();
	t_caravan_set::iterator caravan_iter(caravans.begin());
	t_caravan_set::iterator caravan_end(caravans.end());

	while (caravan_iter != caravan_end)
	{
		t_counted_ptr<t_caravan> const& caravan = *caravan_iter++;

		if (caravan->get_owner() != m_current_player)
		{
			t_counted_ptr<t_town> town = caravan->get_destination();

			if (town->get_owner() == m_current_player)
				town->get_ai_town_data_cache()->inc_threat(town, caravan);
		}
	}

	t_town_list*          towns = m_current_player->get_towns();
	t_town_list::iterator town_iter = towns->begin();
	t_town_list::iterator town_end = towns->end();

	while (town_iter != town_end)
	{
		t_town*               town = *town_iter++;
		t_ai_town_data_cache* town_data = town->get_ai_town_data_cache();

		if (town_data->is_threatened())
		{
			std::list<t_creature_array*> threats;

			town_data->get_threat_list(threats, NULL);

			float value_drop = 0;

			survives_combat_series(&town->get_garrison(), &threats, value_drop);
			town_data->set_value_drop(value_drop);
		}
	}
}

// Dead in retail (never called), and not finished: it looks for the armies that threaten a town
// and those that have moved since, but does nothing with them.
//
// Evidence: size and all 14 calls are those of the debug build.
void t_adventure_ai::update_invalidated_threat()
{
	t_town_list*          towns = m_current_player->get_towns();
	t_town_list::iterator iter = towns->begin();
	t_town_list::iterator end = towns->end();

	iter = towns->begin();
	while (iter != end)
	{
		t_counted_ptr<t_town>        town = *iter++;
		t_ai_town_data_cache*        town_data = town->get_ai_town_data_cache();
		std::list<t_creature_array*> threats;
		std::list<t_creature_array*> moved;

		town_data->get_threat_list(threats, &moved);
	}
}

namespace
{

// The weakest army goes first. Returns the army if it can move and is weaker than the best one.
inline t_creature_array* determine_best_army(t_creature_array& army, t_creature_array* best, float& best_value, bool& is_last)
{
	if (army.get_movement() > 0 && !army.get_ai_data_cache()->is_sleeping())
	{
		if (best != NULL)
			is_last = false;

		float value = army.ai_value();

		if (value < best_value || best == NULL)
		{
			best_value = value;
			best = &army;
		}
	}
	return best;
}

} // namespace

VA(0x0047d0b0, 0x28f)
bool t_adventure_ai::get_next_army()
{
	clear_pending_messages();

	t_creature_array* best = NULL;
	float             best_value = 0;

	m_moving_last_army = true;
	if (m_has_alternate_destination)
		return true;

	t_army_array* armies = m_current_player->get_armies();

	if (armies != NULL)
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
		t_town_list*          towns = m_current_player->get_towns();
		t_town_list::iterator iter = towns->begin();
		t_town_list::iterator end = towns->end();

		while (iter != end)
		{
			t_counted_ptr<t_town> town = *iter++;

			if (town->is_alive() && town->get_virtual_position(m_current_position))
				best = determine_best_army(town->get_garrison(), best, best_value, m_moving_last_army);
		}
	}
	set_current_army(best, true);
	return best != NULL;
}

// One move of the computer's current army. An alternate destination noted before is tried first
// and nothing else. Otherwise the army looks for the best destination within the movement it
// has left, and after a failure looks farther by twice its full movement, in five searches at
// most and four if it has moved already; the last army that has not moved yet, an army in
// danger and a player about to lose look without a limit at once. An army that finds nothing,
// or that has moved before and now stays where it was, sleeps.
VA(0x0047d340, 0x369)
void t_adventure_ai::move_current_army()
{
	assert(m_current_army != NULL);
	if (m_has_alternate_destination)
	{
		if (m_logging)
			m_log << "Moving to ALT\n";
		attempt_move(m_alternate_destination, false);
		m_has_alternate_destination = false;
		return;
	}
	process_garrisoned_army();
	mark_shipyards();
	if (m_current_army_data->is_sleeping())
		return;

	int  movement = m_current_army->get_movement();
	bool searches_all = false;

	if ((m_moving_last_army && !m_current_army_data->has_moved_once()) || impending_defeat() || m_ignore_pathing_danger)
	{
		searches_all = true;
		movement = std::numeric_limits<int>::max();
	}
	if (m_moving_last_army)
		m_last_army = m_current_army;

	t_adv_map_point destination;
	float           value;

	for (int i = 0; i < 5; i++)
	{
		if (choose_destination(movement, destination, value))
		{
			if (m_current_army_data->is_sleeping())
				return;
			if (!m_has_explored)
			{
				t_adventure_tile const& tile = m_map.get_adv_tile(destination);
				bool                    is_unexplored = tile.get_visibility(m_current_team) == k_tile_unexplored;

				if (is_unexplored)
					m_has_explored = true;
			}

			t_adventure_path_data const& data = m_path_finder.get_existing_data(destination);

			m_current_army_data->set_target(destination, value, data.move_cost);

			bool can_change = m_urgent_destinations.empty()
			                  || std::find(m_urgent_destinations.begin(), m_urgent_destinations.end(), destination)
			                         == m_urgent_destinations.end();

			attempt_move(destination, can_change);

			bool has_moved_once = m_current_army_data->has_moved_once();

			if (m_current_army->get_position() == m_current_position && has_moved_once)
				m_current_army_data->set_sleeping(true);
			return;
		}
		if (m_current_army_data->is_sleeping() || searches_all)
			break;
		if (i > 2 && m_current_army_data->has_moved_once())
			break;
		movement += m_current_army->get_max_movement() * 2;
	}
	if (m_logging)
		m_log << "Sleeping NVD\n";
	m_current_army_data->set_sleeping(true);
	m_current_army_data->clear_target();
}

// Before an army leaves a town, it and the garrison take from the town what they can.
VA(0x0047d6e0, 0x2e6)
void t_adventure_ai::process_garrisoned_army()
{
	m_town_is_threatened = false;
	m_has_single_threat = false;
	m_threat = NULL;

	t_town* town = m_current_army->get_town();

	if (town != NULL)
	{
		if (town->get_ai_town_data_cache()->is_threatened())
		{
			m_town_is_threatened = true;

			t_ai_town_data_cache::t_threat_map const& threats = town->get_ai_town_data_cache()->get_threat_map();

			m_has_single_threat = threats.size() == 1;
			if (m_has_single_threat)
				m_threat = threats.begin()->first;
			else
				m_current_army_data->set_sleeping(true);
		}

		t_adv_map_point point;

		if (town->find_adjacent_space(point, *m_current_army))
		{
			t_ai_army new_army(town->get_map(), town->get_owner());

			supplement_army(*town, town->get_garrison(), new_army);
			if (!new_army.empty())
			{
				t_counted_ptr<t_army> army = new t_army(&new_army);

				army->set_owner(m_map.get_player_number(m_current_player->get_color()));
				army->place(m_map, point);
				army->trigger_events();
			}
		}
		else
		{
			t_creature_purchaser purchaser(*town, town->get_garrison(), NULL, true, true);

			purchaser.go_shopping(*town, town->get_garrison(), NULL, false);
			m_current_army_data->set_sleeping(true);
		}
	}
}

// A garrison leaves its town, if there is a place in front of it.
VA(0x0047d9f0, 0x1fb)
t_army* t_adventure_ai::get_army()
{
	t_army* army = m_current_army->get_army();

	if (army == NULL)
	{
		if (!can_create_army())
			return NULL;

		t_adventure_object* object = m_current_army->get_adventure_object();

		if (object != NULL)
		{
			t_adv_map_point point;

			if (object->find_adjacent_space(point, *m_current_army))
			{
				t_counted_ptr<t_army> new_army = new t_army(m_current_army);

				m_current_army->set_ai_data_cache(new t_ai_army_data_cache);
				new_army->set_owner(m_map.get_player_number(m_current_player->get_color()));
				new_army->place(m_map, point);
				return new_army;
			}
		}
		assert(false);
		return NULL;
	}
	return army;
}

// Dead in retail (never called): only build_distance_map() calls it, and nobody calls that.
//
// Evidence: size and calls are those of the debug build, one of them that of
// numeric_limits<unsigned short>::max(), which nothing else in the file uses there.
void t_adventure_ai::clear_distance_map()
{
	m_distance_map.assign(m_map_cell_count, std::numeric_limits<unsigned short>::max());
}

// Empties the danger map.
void t_adventure_ai::clear_danger_map()
{
#line 1289
	PROFILE_BLOCK("t_adventure_ai::clear_danger_map()");

	m_danger_map->assign(m_map_cell_count, 0);
}

void t_adventure_ai::clear_value_map()
{
	m_value_map.assign(m_map_cell_count, 0);
}

// The indices for the danger and for the value of a place. An object that blocks its cell is as
// dangerous as the cell in front of it.
void t_adventure_ai::get_point_indices(t_adv_map_point const& point, int& danger_index, int& value_index)
{
	t_adventure_path_data const& data = m_path_finder.get_existing_data(point);

	if (m_map.is_blocked(point) && m_map.is_trigger(point))
	{
		if (data.step_count == 1)
			danger_index = m_current_position_index;
		else
			danger_index = get_map_index(m_map, data.previous);
		value_index = get_map_index(m_map, point);
	}
	else
		value_index = danger_index = get_map_index(m_map, point);
}

VA(0x0047dcd0, 0x24c)
float t_adventure_ai::calculate_value_of_location(t_adv_map_point const& point)
{
	int danger_index;
	int value_index;

	get_point_indices(point, danger_index, value_index);

	t_adventure_path_data const& data = m_path_finder.get_existing_data(point);

	if (!m_urgent_destinations.empty()
	    && std::find(m_urgent_destinations.begin(), m_urgent_destinations.end(), point) != m_urgent_destinations.end())
		return data.value - data.move_cost / 10000.0f;

	float danger = (*m_danger_map)[danger_index];
	float total_danger = danger + data.danger;

	if (ignore_pathing_danger())
	{
		if (danger < 0.95f)
			return m_value_map[value_index] * k_value_scale / data.move_cost;
		return 0;
	}
	if (total_danger >= 0.95f)
		return 0;

	float loss = total_danger * m_current_army_value;

	if (data.value - loss < 0)
		return 0;

	float value = m_value_map[value_index] - loss;

	if (point == m_current_army_data->get_target() && value > 0)
		value += k_old_target_bonus;
	value *= k_value_scale;
	value /= data.move_cost;
	return value;
}

VA(0x0047dfc0, 0x406)
bool t_adventure_ai::choose_destination(int movement, t_adv_map_point& destination, float& value)
{
#line 1364
	PROFILE_BLOCK("t_adventure_ai::choose_destination()");

	std::vector<t_adv_map_point> destinations;

	find_potential_destinations(destinations, movement, false);
	if (m_current_army_data->is_sleeping())
		return false;
	value = 0;

	int count = destinations.size();
	int best = -1;

	for (int i = 0; i < count; i++)
	{
		float new_value = calculate_value_of_location(destinations[i]);

		if (new_value > value)
		{
			value = new_value;
			best = i;
		}
	}
	if (best == -1)
	{
		m_log << "Picked: (none)\n";
		m_log.flush();
		return false;
	}
	destination = destinations[best];
	if (m_logging)
	{
		int                          index = get_map_index(m_map, destination);
		float                        danger = (*m_danger_map)[index];
		t_adventure_path_data const& data = m_path_finder.get_existing_data(destination);

		m_log << format_string("Picked: (%d,%d,%d) - MC:%d V:%.2f DV:%.2f MDV:%.2f\n", destination.row, destination.column,
		                       destination.level, data.move_cost, value, danger, data.danger);
		m_log.flush();
	}
	return true;
}

// All cells near the object have its value.
void t_adventure_ai::mark_object_on_value_map(t_adventure_object const& object, float value)
{
	std::list<t_adv_map_point> const&          points = get_cache().get_value_points(&m_map, &object, m_current_player);
	std::list<t_adv_map_point>::const_iterator iter;

	for (iter = points.begin(); iter != points.end(); ++iter)
		m_value_map[get_map_index(m_map, *iter)] += value;
}

// The objects that the army can reach. If there is danger, cells without it are destinations too,
// and so are cells that the player has not seen yet.
//
// The danger is the part of its value that the army would lose, added up for all enemies:
//
//      0           0.2                  0.95   1
//     +-------------+---------------------+----+---->
//                   |                     |    |
//                   |                     |    +- a way that costs so much is not taken, unless
//                   |                     |       the army or the player is lost anyway
//                   |                     +- a place is too dangerous, together with the way to it;
//                   |                        an army that stands there counts as lost
//                   +- an army that stands there looks for safe cells, too
VA(0x0047e3e0, 0xca4)
void t_adventure_ai::find_potential_destinations(std::vector<t_adv_map_point>& destinations, int movement, bool keep_values)
{
#line 1419
	PROFILE_BLOCK("t_adventure_ai::find_potential_destinations()");

	t_town* town = NULL;

	clear_pending_messages();
	m_urgent_destinations.clear();
	if (!keep_values)
		clear_value_map();

	std::list<t_adv_map_point> points;
	std::list<t_adv_map_point> safe_points;
	std::list<t_adv_map_point> unexplored_points;

	m_path_finder.set_path_type(k_path_search_destinations);
	m_path_finder.set_army(m_current_army);
	m_path_finder.set_danger_map(m_danger_map);
	m_path_finder.seed_position(points, movement);
	// The rest of the function has a timer of its own.
#line 1434
	static t_profile_marker post_path_marker("t_adventure_ai::find_potential_destinations() post path",
	                                         format_string("%s(%d)", __FILE__, __LINE__));
	t_profile_timer         post_path_timer(post_path_marker, true);

	bool seeks_safety = m_current_danger > 0.2f;

	for (std::list<t_adv_map_point>::iterator iter = points.begin(); iter != points.end(); ++iter)
	{
		t_adv_map_point const& point = *iter;
		t_adventure_path_data& data = m_path_finder.get_existing_data(point);
		int                    map_index = get_map_index(m_map, point);

		if (point == m_current_position || !m_current_army->is_in_patrol_radius(point))
			continue;

		t_adventure_tile const& tile = m_map.get_adv_tile(point);
		float                   danger = (*m_danger_map)[map_index];
		float                   total_danger = danger + data.danger;
		bool                    is_dangerous = total_danger > 0.95f;
		bool                    is_trigger = tile.is_trigger(point.on_bridge);

		if (!is_trigger && ((seeks_safety && !is_dangerous) || (m_ignore_pathing_danger && danger < 1.0f)) && !m_has_single_threat)
		{
			safe_points.push_back(point);
			continue;
		}

		bool is_unexplored = tile.get_visibility(m_current_team) == k_tile_unexplored;

		if (is_unexplored && !is_dangerous && !m_has_single_threat)
		{
			if (is_trigger)
				continue;
			unexplored_points.push_back(point);
			continue;
		}
		if (!is_trigger || is_unexplored)
			continue;

		t_adventure_object* object = m_map.get_trigger_object(data.previous, data.direction, m_current_army);

		if (object == NULL || m_current_army->get_adventure_object() == object)
			continue;

		data.value = object->ai_value(*this, *m_current_army, data.move_cost);
		if (data.value > 0 && !keep_values)
			mark_object_on_value_map(*object, data.value);
		if (m_moving_last_army)
		{
			town = object->get_town();
			if (town != NULL && m_current_player == town->get_owner() && town->has(k_building_caravan))
				m_current_army_data->compare_nearest_town(town, data.move_cost);
		}

		town = object->get_town();
		if (town != NULL)
		{
			t_ai_town_data_cache* town_data = town->get_ai_town_data_cache();

			if (impending_defeat() || (town_data->is_threatened() && town_data->get_value_drop() >= 0.95f))
			{
				m_urgent_destinations.push_back(point);
				destinations.push_back(point);
				continue;
			}
		}
		if (is_dangerous)
		{
			if (!m_town_is_threatened || object->get_creature_array() != m_threat)
				continue;
			// The army stays and waits for the enemy.
			m_current_army_data->set_sleeping(true);
			return;
		}
		if (m_town_is_threatened)
		{
			if (object->get_creature_array() != m_threat)
				continue;
			// Retail bug: this destination can get into the list twice.
			m_urgent_destinations.push_back(point);
			destinations.push_back(point);
		}
		if (m_logging)
		{
			m_log << format_string("  (%3d,%3d,%3d) - V:%.2f ", point.row, point.column, point.level, data.value);
			if (data.barrier != 0)
				m_log << format_string("BV:%.2f ", data.barrier);
			if (total_danger != 0)
				m_log << format_string("DV:%.2f ", total_danger);
			if (data.danger != 0)
				m_log << format_string("MDV:%.2f ", data.danger);
			m_log << '\n';
			m_log.flush();
		}
		if (data.value > 0)
			destinations.push_back(point);
	}

	for (iter = safe_points.begin(); iter != safe_points.end(); ++iter)
	{
		t_adv_map_point const& point = *iter;
		t_adventure_path_data& data = m_path_finder.get_existing_data(point);

		if (!data.enemy_near)
		{
			int map_index = get_map_index(m_map, point);

			m_value_map[map_index] = k_safe_value;
			data.value = k_safe_value;
			destinations.push_back(point);
		}
	}

	for (iter = unexplored_points.begin(); iter != unexplored_points.end(); ++iter)
	{
		t_adv_map_point const& point = *iter;
		t_adventure_path_data& data = m_path_finder.get_existing_data(point);
		float                  value = !m_has_explored ? k_first_unexplored_value : k_next_unexplored_value;
		int                    map_index = get_map_index(m_map, point);

		m_value_map[map_index] = value;
		data.value = value;
		destinations.push_back(point);
	}
}

// Dead in retail (never called).
//
// Evidence: size and all calls are those of the debug build.
void t_adventure_ai::build_distance_map()
{
	clear_distance_map();

	t_army_array*          armies = m_current_player->get_armies();
	t_army_array::iterator iter = armies->begin();
	t_army_array::iterator end = armies->end();

	while (iter != end)
	{
		clear_pending_messages();

		t_army* army = *iter++;

		if (army == m_current_army)
			continue;
		mark_army_on_distance_map(army);
	}
}

// Dead in retail (never called): only build_distance_map() calls it, and nobody calls that.
//
// Evidence: size and all calls are those of the debug build.
void t_adventure_ai::mark_army_on_distance_map(t_army* army)
{
	typedef std::vector<t_adv_ai_data_cache::t_distance_point> t_point_list;

	t_point_list const& points =
		get_cache().get_distance_points(&m_map, army->get_position(), army->get_movement(), army);

	for (t_point_list::const_iterator iter = points.begin(); iter != points.end(); ++iter)
	{
		t_adv_ai_data_cache::t_distance_point const& point = *iter;
		unsigned short&                              distance = m_distance_map[point.index];

		if (point.distance < distance)
			distance = point.distance;
	}
}

// Builds the map of the danger for the current army: every army, every garrison of a town and
// every garrison of a player of another team adds what the current army would lose in a fight
// with it to the cells that it can reach. Those of the own team, of an eliminated player and
// the dead add nothing. The first pass of a turn also raises the bounty on each of them for
// the objects of the player that lie within its reach.
VA(0x0047f130, 0x52b)
void t_adventure_ai::build_danger_map()
{
#line 1636
	PROFILE_BLOCK("t_adventure_ai::build_danger_map()");

	clear_danger_map();

	std::list<t_counted_ptr<t_army> >::iterator army_iter = m_map.get_armies_begin();
	std::list<t_counted_ptr<t_army> >::iterator army_end = m_map.get_armies_end();

	while (army_iter != army_end)
	{
		clear_pending_messages();

		t_counted_ptr<t_army> army = *army_iter++;

		if (skip_danger_validation(army))
			continue;
		mark_army_on_danger_map(army, !m_bounties_are_counted);
	}

	std::list<t_counted_ptr<t_town> >::iterator town_iter = m_map.get_towns_begin();
	std::list<t_counted_ptr<t_town> >::iterator town_end = m_map.get_towns_end();

	while (town_iter != town_end)
	{
		clear_pending_messages();

		t_creature_array* garrison = &(*town_iter++)->get_garrison();

		if (skip_danger_validation(garrison))
			continue;
		mark_army_on_danger_map(garrison, !m_bounties_are_counted);
	}

	int player_count = m_map.get_player_count();

	for (int i = 0; i < player_count; i++)
	{
		t_player* player = &m_map.get_player(i);

		if (same_team(player, m_current_player) || player->is_eliminated())
			continue;

		t_player::t_garrison_list           garrisons = player->get_garrisons();
		t_player::t_garrison_list::iterator garrison_iter = garrisons.begin();
		t_player::t_garrison_list::iterator garrison_end = garrisons.end();

		while (garrison_iter != garrison_end)
		{
			clear_pending_messages();

			t_creature_array* garrison = &(*garrison_iter++)->get_garrison();

			if (skip_danger_validation(garrison))
				continue;
			mark_army_on_danger_map(garrison, !m_bounties_are_counted);
		}
	}
	m_bounties_are_counted = true;
}

// Whether the army is no danger for the current one.
bool t_adventure_ai::skip_danger_validation(t_creature_array* army) const
{
	t_player* owner = army->get_owner();

	return army == m_current_army || (owner != NULL && (owner->get_team() == m_current_team || owner->is_eliminated()))
		|| army->is_graveyard() || !army->is_alive();
}

VA(0x0047f670, 0x10b)
void t_adventure_ai::mark_army_on_danger_map(t_creature_array* army, bool count_bounty)
{
	float loss = value_lost_in_combat(m_current_army, army, false);

	if (loss == 0)
		return;

	std::list<t_adv_map_point> const&          points = get_cache().get_danger_points(&m_map, army);
	std::list<t_adv_map_point>::const_iterator iter = points.begin();
	std::list<t_adv_map_point>::const_iterator end = points.end();

	while (iter != end)
	{
		t_adv_map_point const& point = *iter++;
		int index = ((point.on_bridge * m_level_count + point.level) * m_map_size + point.row) * m_map_size + point.column;

		(*m_danger_map)[index] += loss;
		if (count_bounty)
		{
			t_adventure_object* object = m_map.get_trigger_object(point, army);

			if (object != NULL && object->get_owner() == m_current_player && army->get_owner() != NULL)
			{
				float value = object->ai_value(*this, *army, 1);

				army->get_ai_data_cache()->increment_bounty(value);
			}
		}
	}
}

// Marks the water cells where the player can put a new ship.
VA(0x0047f780, 0x3dc)
void t_adventure_ai::mark_shipyards()
{
	clear_shipyards();

	t_player* player = m_current_player;

	m_ship_construction_barrier = (player->get_material_values() * m_boat_cost).get_sum();
	if (player->get_funds() < m_boat_cost)
		return;

	std::list<t_counted_ptr<t_adv_shipyard> >&          shipyards = m_map.get_shipyards();
	std::list<t_counted_ptr<t_adv_shipyard> >::iterator iter = shipyards.begin();
	std::list<t_counted_ptr<t_adv_shipyard> >::iterator end = shipyards.end();
	t_adv_map_point                                     position;

	while (iter != end)
	{
		t_counted_ptr<t_adv_shipyard> shipyard = *iter++;

		if (!shipyard->find_new_ship_position(position))
			continue;
		if (same_team(shipyard->get_owner(), player))
		{
			t_adventure_tile& tile = m_map.get_adv_tile(position);

			tile.ai_set_can_build_ship(true, shipyard->get_map_id());
			m_marked_shipyards.push_back(&tile);
		}
	}

	t_town_list* towns = player->get_towns();

	if (towns == NULL)
		return;

	int town_count = towns->size();

	for (int i = 0; i < town_count; i++)
	{
		t_counted_ptr<t_town> town = (*towns)[i];
		bool                  has_shipyard = town->has(k_building_shipyard);

		if (has_shipyard
		    || (town->can_build(k_building_shipyard) && town->is_enabled(k_building_shipyard) && !town->has_built()))
		{
			t_building_traits const& traits = get_traits(town->get_type(), k_building_shipyard);
			t_material_array         cost = m_boat_cost;

			if (!has_shipyard)
				cost += traits.cost;
			// Retail bug: this leaves out the town if there is just as much as the cost of one
			// material, even if both are zero.
			if (player->get_funds() <= cost)
				continue;

			t_adv_map_point ship_position;

			if (town->find_new_ship_position(ship_position, false))
			{
				t_adventure_tile& tile = m_map.get_adv_tile(ship_position);

				tile.ai_set_can_build_ship(true, town->get_map_id());
				m_marked_shipyards.push_back(&tile);
			}
		}
	}
}

void t_adventure_ai::clear_shipyards()
{
	while (!m_marked_shipyards.empty())
	{
		t_adventure_tile* tile = m_marked_shipyards.back();

		m_marked_shipyards.pop_back();
		tile->ai_set_can_build_ship(false, k_no_object);
	}
}

static int const k_no_safe_step = -1; // the army would end each step in danger; the name is ours

// Shortens the path so that the army does not end its turn in danger.
VA(0x0047fb60, 0x251)
void t_adventure_ai::trim_path(t_adv_map_point const& destination)
{
	int   movement = m_current_army->get_movement();
	float danger = m_path_finder.get_existing_data(m_current_position).danger + m_current_danger;
	bool  is_dangerous = danger >= 1.0f;
	int   safe_step = k_no_safe_step;
	int   first_step = m_current_path.size() - 1; // the path begins at the destination
	int   i;

	for (i = first_step; i >= 0; i--)
	{
		t_adventure_path_point const& step = m_current_path[i];
		int                           index = get_map_index(m_map, step);
		t_adventure_path_data const&  step_data = m_path_finder.get_existing_data(step);
		float                         step_danger = (*m_danger_map)[index] + step_data.danger;
		bool                          step_is_dangerous = step_danger >= 1.0f;
		bool                          has_trigger = m_map.get_trigger_object(step, step_data.direction, m_current_army) != NULL;

		if (step.move_cost > movement || has_trigger)
		{
			if (i == first_step)
			{
				if (!is_dangerous && (step_is_dangerous || has_trigger))
				{
					m_current_army_data->set_sleeping(true);
					if (m_logging)
						m_log << "Sleeping - 1 step danger";
				}
				return;
			}
			if (!is_dangerous)
				return;
			break;
		}
		if (!step_is_dangerous)
			safe_step = i;
		is_dangerous = step_is_dangerous;
	}
	log_path(safe_step);
	apply_trim(safe_step, i, destination);
}

// Leaves out the part of the path before the step, or before none for k_no_safe_step. The path was
// looked at down to last_step; -1 if that was all of it.
VA(0x0047fdc0, 0x1ef)
void t_adventure_ai::apply_trim(int step, int last_step, t_adv_map_point const& destination)
{
	if (step == 0 || impending_defeat() || ignore_pathing_danger())
		return;
	if (step == k_no_safe_step)
	{
		if (last_step == -1)
		{
			if (std::find(m_urgent_destinations.begin(), m_urgent_destinations.end(), destination)
			    != m_urgent_destinations.end())
				return;

			t_adventure_object* object = m_map.get_trigger_object(m_current_path[0], m_current_army);

			if (object == NULL)
				return;

			t_town* town = object->get_town();

			if ((town != NULL && town->get_ai_town_data_cache()->is_threatened()) || m_current_army_data->get_urgent_target())
				return;
			// Retail bug: the step is -1 here, so the path grows by whatever stands before it.
		}
		else
		{
			m_current_army_data->set_sleeping(true);
			if (m_logging)
				m_log << "Sleep - (No safe step)\n";
			return;
		}
	}
	m_current_path.erase(&m_current_path[0], &m_current_path[step]);
}

VA(0x0047ffb0, 0x285)
void t_adventure_ai::log_path(int trimmed_step)
{
	if (m_logging)
	{
		m_log << "Path: ";

		int count = m_current_path.size();

		for (int i = 0; i < count; i++)
		{
			t_adventure_path_point const& step = m_current_path[i];
			int                           index = get_map_index(m_map, step);
			float                         danger = (*m_danger_map)[index];

			m_log << format_string("[(%d,%d,%d) MC:%u AMC:%u MR:%u DV:%.2f MDV:%.2f)] ", step.row, step.column, step.level,
			                       step.move_cost, step.adjusted_move_cost, step.movement_left, danger, step.danger);
		}
		m_log << '\n';
		if (trimmed_step != k_no_safe_step)
			m_log << format_string("Triming path: %d\n", trimmed_step);
		m_log.flush();
	}
}

VA(0x00480240, 0x28)
void t_adventure_ai::halt_movement()
{
	if (m_mover.get() != NULL)
		m_mover->cancel_move();
}

VA(0x00480270, 0x6c0)
void t_adventure_ai::attempt_move(t_adv_map_point const& destination, bool can_change)
{
#line 1946
	PROFILE_BLOCK("t_adventure_ai::attempt_move()");

	t_counted_ptr<t_adventure_map> map = &m_map; // the game can end while the army moves
	t_army*                        army = get_army();

	if (army == NULL)
	{
		m_current_army_data->set_sleeping(true);
		return;
	}
	if (army->get_creature_array() != m_current_army)
		set_current_army(army, false);
	m_current_army_data->set_moved_once(true);
	m_path_finder.get_path(destination, m_current_path);
	trim_path(destination);
	army->set_path(m_current_path);
	{
#line 1969
		PROFILE_BLOCK("t_adventure_ai::attempt_move() entire move");

		m_mover = new t_ai_army_mover(army->get_map_window(), army, this, &m_path_finder, can_change);
		m_mover->on_idle();
		while (!m_map.is_game_over() && (!m_mover->is_done() || m_map.get_map_window()->enemy_is_moving()))
			process_message();
	}
	if (m_map.is_game_over())
		return;
	if (m_has_alternate_destination)
	{
		if (m_logging)
			m_log << format_string("Picked alt dest: (%d,%d,%d)\n", m_alternate_destination.row,
			                       m_alternate_destination.column, m_alternate_destination.level);
		m_mover = NULL;
		return;
	}
	if (m_mover->is_multiple_turn_move() && m_current_army->get_position() == m_mover->get_actual_destination())
	{
		if (m_logging)
			m_log << "Sleeping MTM\n";
		m_current_army_data->set_sleeping(true);
	}
	if (m_logging)
	{
		t_adv_map_point const& position = m_current_army->get_position();
		int                    index = get_map_index(m_map, position);
		float                  danger = (*m_danger_map)[index];

		m_log << "MPs Remaining : " << m_current_army->get_movement()
			  << format_string(" DV: %.2f (%d,%d,%d) Sleeping: %d ", danger, position.row, position.column, position.level,
		                       m_current_army_data->is_sleeping() ? 1 : 0)
			  << '\n';
		m_log.flush();
	}
	m_mover = NULL;
	clear_pending_messages();
}

VA(0x00480950, 0x32)
float t_adventure_ai::scale_for_aggression(t_player const* player, t_player const* victim) const
{
	if (victim != NULL && player != NULL && player->get_team() == victim->get_team())
		return 0;
	return 1;
}

VA(0x00480990, 0x36)
float t_adventure_ai::scale_for_combat_aggression(t_player const* attacker, t_player const* defender) const
{
	if ((attacker != NULL && defender != NULL && attacker->get_team() == defender->get_team()) || (attacker == NULL && defender == NULL))
		return 0;
	return 1;
}

VA(0x004809d0, 0x7)
float t_adventure_ai::get_land_coverage() const
{
	return m_land_coverage;
}

VA(0x004809e0, 0xa3)
void t_adventure_ai::reset_danger()
{
	m_data_cache.reset_danger();
}

VA(0x00480a90, 0x86)
void t_adventure_ai::start_game()
{
	build_damage_spell_list();
	calculate_land_coverage();
	calculate_spell_immunity_levels();
}

void t_adventure_ai::calculate_spell_immunity_levels()
{
	for (t_spell spell = enum_add(k_spell_none, 1); spell < k_spell_count; enum_incr(spell))
	{
		t_ai_spell_type type = get_ai_spell_type(spell);

		if (type == k_ai_spell_blessing || type == k_ai_spell_summoning || type == k_ai_spell_healing)
			continue;
		m_spell_immunity_levels += get_spell_level(spell);
	}
}

VA(0x00480b20, 0x196)
void t_adventure_ai::calculate_land_coverage()
{
	float           land_count = 0;
	float           rough_count = 0;
	int             count = 0;
	int             size = m_map.get_size();
	int             level_count = m_map.get_num_levels();
	t_adv_map_point point;

	// Retail bug: point.on_bridge is not set.
	for (point.level = 0; point.level < level_count; point.level++)
	{
		for (point.row = 0; point.row < size; point.row++)
		{
			int end = m_map.get_row_end(point.row);

			for (point.column = m_map.get_row_start(point.row); point.column < end; point.column++)
			{
				t_adventure_tile const& tile = m_map.get_adv_tile(point);

				if (tile.is_blocked(point.on_bridge))
					continue;
				count++;
				if (get_terrain_cost(tile.get_terrain()) > k_basic_terrain_cost)
					rough_count += 1;
				if (m_map.is_land(point))
					land_count += 1;
			}
		}
	}
	m_land_coverage = land_count / count;
	m_rough_coverage = rough_count / count;
}

// Retail bug: how much of the map is slow ground (m_rough_coverage) is neither saved nor worked out
// again. After loading it is 0, and Pathfinding is worth nothing to the computer players.
VA(0x00480cc0, 0xde)
bool t_adventure_ai::read(std::streambuf& stream, int version)
{
	if (version < k_saved_game_version_with_ai_data)
	{
		calculate_land_coverage();
		return true;
	}

	int ai_version = get<unsigned char>(stream);

	m_land_coverage = get<float>(stream);
	if (ai_version < 1)
		m_spell_immunity_levels = 1;
	else
		m_spell_immunity_levels = get<int>(stream);
	return true;
}

VA(0x00480da0, 0x9f)
bool t_adventure_ai::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, 1);
	put<float>(stream, m_land_coverage);
	put<int>(stream, m_spell_immunity_levels);
	return true;
}

VA(0x00480e40, 0x7)
float t_adventure_ai::get_rough_coverage() const
{
	return m_rough_coverage;
}

VA(0x00480e50, 0x7)
int t_adventure_ai::get_spell_immunity_levels() const
{
	return m_spell_immunity_levels;
}

void t_adventure_ai::build_damage_spell_list()
{
	for (t_spell spell = enum_add(k_spell_none, 1); spell < k_spell_count; enum_incr(spell))
	{
		if (get_ai_spell_type(spell) == k_ai_spell_damage)
			m_damage_spells.push_back(spell);
	}
}

// Dead in retail (never called): only ai_get_best_spell() calls it, and nobody calls that.
std::vector<t_spell> const& t_adventure_ai::get_damage_spells() const
{
	return m_damage_spells;
}

// Dead in retail (never called).
int t_adventure_ai::get_buildable_mage_guild_level() const
{
	return m_buildable_mage_guild_level;
}

// Dead in retail (never called).
//
// The level below the one that can be built next.
//
// Evidence: the size is that of the debug build, which has no call here.
int t_adventure_ai::get_mage_guild_level() const
{
	return m_buildable_mage_guild_level > 0 ? m_buildable_mage_guild_level - 1 : 0;
}

// Dead in retail (never called): the best mage guild that a town of the player can build now, from
// 1 to 5, or 0.
//
// Evidence: size and all calls are those of the debug build. can_build and has() give the same code
// there, but with has() the file would have a function of the exceptions that Complete takes from
// adventure_map. Chosen for the match, not proven: the numbers from which highest and level start,
// and the line that sets the member to 0 in front of the loop; `if (count != 0)` around the loop is
// as long.
void t_adventure_ai::calculate_mage_guild_level()
{
	int          highest = -1;
	t_town_list* towns = m_current_player->get_towns();

	if (towns == NULL)
		return;

	int count = towns->size();

	m_buildable_mage_guild_level = 0;
	for (int i = 0; i < count; i++)
	{
		t_counted_ptr<t_town> town = (*towns)[i];

		for (int level = k_spell_level_count - 1; level > highest; level--)
		{
			if (town->can_build(enum_add(k_building_mage_guild_1, level)))
				highest = level;
		}
	}
	m_buildable_mage_guild_level = highest + 1;
}

// The armies that belong to nobody.
VA(0x00480e60, 0x25a)
void t_adventure_ai::do_neutral_player()
{
	t_owned_ptr<t_override_input> override_input;

	if (get_enable_auto_play())
		override_input.reset(new t_override_input);
	t_game_application::set_cursor_visible(false);

	int                                         local_player = m_map.get_local_player_number();
	std::list<t_counted_ptr<t_army> >::iterator iter = m_map.get_armies_begin();

	while (iter != m_map.get_armies_end() && ((*iter)->get_owner() != NULL || (*iter)->is_graveyard()))
		++iter;
	while (!m_map.is_game_over() && iter != m_map.get_armies_end())
	{
		t_counted_ptr<t_army> army = *iter;

		do
			++iter;
		while (iter != m_map.get_armies_end() && ((*iter)->get_owner() != NULL || (*iter)->is_graveyard()));

		t_patrol_type patrol_type = army->get_patrol_type();

		if (patrol_type == k_patrol_guard)
		{
			if (m_map.guards_can_move())
				process_guarding_army(*army);
		}
		else
			process_wandering_army(*army);
	}
	if (!m_map.is_game_over() && m_map.is_hotseat())
		m_map.set_local_player(local_player);
	t_game_application::set_cursor_visible(true);
}

VA(0x004810c0, 0x3f0)
void t_adventure_ai::process_wandering_army(t_army& army)
{
	int             direction = army.ai_get_wander_direction();
	t_adv_map_point position = army.get_position();
	int             movement = army.get_movement() / 2;
	int             tries = 0;
	bool            is_changed;
	int             new_direction;
	t_wander_target target;

	do
	{
		is_changed = false;

		bool any_direction = random(0, 3) == 0;

		target = select_wandering_destination(army, direction, movement, false, any_direction, new_direction);
		if (target == k_wander_nowhere)
		{
			if (direction != k_no_wander_direction)
			{
				direction = new_direction;
				army.ai_set_wander_direction(direction);
				is_changed = true;
				continue;
			}
			break;
		}
		if (any_direction)
		{
			t_adventure_path const& path = army.get_path();

			if (path.size() > 0)
			{
				int    column_offset = path[0].column - position.column;
				int    row_offset = path[0].row - position.row;
				double angle;

				direction = offset_to_direction(row_offset, column_offset, angle);
			}
		}
		else if (direction == k_no_wander_direction)
			direction = new_direction;
	} while (is_changed && tries++ < 2);

	int chance = army.get_patrol_radius() == k_unlimited_patrol_radius ? 3 : 2;

	// Now and then it stays where it is.
	if (target == k_wander_free_cell && random(0, chance) == 0)
		return;

	t_adventure_path const& path = army.get_path();

	if (path.size() > 0)
	{
		if (path[0] != army.get_position())
		{
			t_counted_ptr<t_army_mover> mover = new t_army_mover(army.get_map_window(), &army, true, NULL);

			while (!mover->is_done())
				process_message();
		}
	}
	if (target == k_wander_free_cell)
	{
		t_wander_target new_target = select_wandering_destination(army, direction, movement, true, false, new_direction);

		if (new_target == k_wander_enemy)
		{
			t_counted_ptr<t_army_mover> mover = new t_army_mover(army.get_map_window(), &army, true, NULL);

			while (!mover->is_done())
				process_message();
		}
	}
	army.ai_set_wander_direction(direction);
}

static int const k_wander_radius = 6;       // in cells
static int const k_direction_tolerance = 5; // directions with so few cells less than the best one count as well

// Sets the path of the army to an enemy near it, or to a free cell. The new direction is one
// where it has much space.
VA(0x004814b0, 0xe1c)
t_adventure_ai::t_wander_target t_adventure_ai::select_wandering_destination(t_army& army, int direction, int movement,
                                                                             bool only_enemies, bool any_direction,
                                                                             int& new_direction)
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	new_direction = k_no_wander_direction;

	std::list<t_adv_map_point> reachable;
	t_adventure_path_finder    path_finder(m_map);

	path_finder.set_army(&army);
	path_finder.set_path_type(k_path_search_wandering);
	path_finder.seed_position(reachable, movement);

	t_adv_map_point              position = army.get_position();
	t_adv_map_point              enemy_destination;
	std::vector<t_adv_map_point> possible_destinations;
	std::vector<t_adv_map_point> direction_destinations[k_direction_count];
	int                          enemy_cost = -1;
	t_player*                    enemy_player = NULL;
	int                          counts[k_direction_count]; // of the cells in each direction

	std::fill(counts, counts + k_direction_count, 0);
	for (std::list<t_adv_map_point>::iterator iter = reachable.begin(); iter != reachable.end(); ++iter)
	{
		t_adv_map_point const&       point = *iter;
		t_adventure_path_data const& data = path_finder.get_existing_data(point);

		if (point.column < m_map.get_row_start(point.row) || point.column >= m_map.get_row_end(point.row))
			continue;
		if (enemy_cost != -1 && enemy_cost < data.move_cost)
			continue;
		if (position.level != point.level)
			continue;

		int row_offset = point.row - position.row;
		int column_offset = point.column - position.column;

		if (row_offset * row_offset + column_offset * column_offset > k_wander_radius * k_wander_radius)
			continue;

		int patrol_radius = army.get_patrol_radius();

		if (patrol_radius != k_unlimited_patrol_radius)
		{
			patrol_radius *= patrol_radius;

			t_adv_map_point home = army.get_initial_location();
			int             home_row_offset = point.row - home.row;
			int             home_column_offset = point.column - home.column;

			if (home_column_offset * home_column_offset + home_row_offset * home_row_offset > patrol_radius)
				continue;
		}

		t_adventure_tile const& tile = m_map.get_adv_tile(point);
		double                  angle;
		int                     point_direction = offset_to_direction(row_offset, column_offset, angle);

		counts[point_direction]++;
		if (!tile.is_trigger(point.on_bridge))
		{
			if (only_enemies || enemy_cost != -1 || data.enemy_near)
				continue;

			if (direction != k_no_wander_direction && !any_direction)
			{
				double difference = k_direction_angles[direction];

				if (angle > difference)
					difference = angle - difference;
				else
					difference -= angle;
				if (difference > k_pi)
					difference = k_two_pi - difference;
				if (difference > k_wander_angle)
					continue;
			}
			for (t_direction i = k_direction_northeast; i < k_direction_count; enum_incr(i))
			{
				t_adv_map_point neighbor = point + offsets[i];

				if (neighbor.row < 0 || neighbor.row >= m_map.get_size()
				    || neighbor.column < m_map.get_row_start(neighbor.row)
				    || neighbor.column >= m_map.get_row_end(neighbor.row))
					continue;
				if (m_map.is_trigger(neighbor))
				{
					t_adventure_object* object = m_map.get_trigger_object(neighbor, &army);

					if (object == NULL || dynamic_cast<t_army*>(object) == NULL || object->get_owner() == NULL)
						continue;
				}
			}
			if (direction != k_no_wander_direction || any_direction)
				possible_destinations.push_back(point);
			else
				direction_destinations[point_direction].push_back(point);
			continue;
		}

		int const* trigger = tile.triggers_end(point.on_bridge);
		int const* first = tile.triggers_begin(point.on_bridge);

		if (trigger == first)
			continue;
		while (trigger-- != first)
		{
			t_adventure_object* object = &m_map.get_adv_object(*trigger);

			assert(object != NULL);

			t_army* enemy = object->get_army();

			if (object->get_owner() != NULL && enemy == NULL)
			{
				if (army.get_living_hero_count() == 0)
					continue;

				t_creature_array* garrison = object->get_creature_array();

				if (garrison != NULL && army.get_living_hero_count() != 0 && !garrison->empty()
				    && !should_neutral_army_attack(army, *garrison))
					continue;
				if (dynamic_cast<t_owned_adv_object*>(object) != NULL)
				{
					enemy_cost = data.move_cost;
					enemy_destination = point;
					enemy_player = object->get_owner();
				}
				else
					assert(false);
			}
			else if (enemy != NULL && enemy->get_owner() != NULL && should_neutral_army_attack(army, *enemy)
			         && enemy->get_stealth_level() <= army.get_anti_stealth_level() && !enemy->is_graveyard()
			         && !enemy->is_boat())
			{
				enemy_destination = point;
				enemy_cost = data.move_cost;
				enemy_player = enemy->get_owner();
			}
		}
	}

	// Retail bug: the greatest count stays 0 if the first direction has it.
	int greatest_count = 0;
	int i = 0;

	new_direction = k_direction_northeast;
	for (i = 1; i < k_direction_count; i++)
	{
		if (counts[new_direction] <= counts[i])
		{
			greatest_count = counts[i];
			new_direction = i;
		}
	}

	std::vector<int> best_directions;

	for (i = 0; i < k_direction_count; i++)
	{
		int difference = greatest_count - counts[i];

		if (difference < 0)
			difference *= -1;
		if (difference < k_direction_tolerance)
			best_directions.push_back(i);
	}

	int direction_choices = best_directions.size();

	if (direction_choices != 0)
		new_direction = best_directions[direction_choices > 1 ? random(0, direction_choices - 1) : 0];
	else
		new_direction = k_direction_northeast;
	if (enemy_cost != -1)
	{
		if (enemy_player != NULL)
			request_player(m_map, enemy_player, false);

		t_adventure_path path;

		path_finder.get_path(enemy_destination, path);
		army.set_path(path);
		return k_wander_enemy;
	}
	else
	{
		std::vector<t_adv_map_point>& candidates =
			direction == k_no_wander_direction && !any_direction ? direction_destinations[new_direction]
			                                                     : possible_destinations;
		int count = candidates.size();

		if (count == 0)
			return k_wander_nowhere;

		t_adventure_path path;

		if (count == 1)
			path_finder.get_path(candidates[0], path);
		else
			path_finder.get_path(candidates[random(0, count - 1)], path);

		army.set_path(path);
		return k_wander_free_cell;
	}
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
} // namespace

VA(0x004822d0, 0x8c2)
void t_adventure_ai::process_guarding_army(t_army& army)
{
	t_adventure_path_finder    finder(m_map);
	std::list<t_adv_map_point> points;

	finder.set_army(&army);
	finder.set_path_type(k_path_search_guarding);
	finder.seed_position(points, army.get_movement() / 2);

	bool                                 is_attacking = false;
	t_player*                            player = NULL;
	std::list<t_adv_map_point>::iterator iter;

	for (iter = points.begin(); iter != points.end(); ++iter)
	{
		t_adv_map_point const&  point = *iter;
		t_adventure_tile const& tile = m_map.get_adv_tile(point);
		int const*              trigger = tile.triggers_end(point.on_bridge);
		int const*              first = tile.triggers_begin(point.on_bridge);

		if (trigger == first)
			continue;
		while (trigger-- != first)
		{
			t_adventure_object* object = &m_map.get_adv_object(*trigger);

			assert(object != NULL);
			if (object->get_owner() == NULL)
				continue;

			t_army* enemy = object->get_army();

			if (enemy != NULL)
			{
				if ((enemy->is_boat() && enemy->empty()) || enemy->is_graveyard() || !should_neutral_army_attack(army, *enemy))
					continue;
				if (enemy->get_stealth_level() > army.get_anti_stealth_level())
					continue;

				t_adventure_path path;
				bool             is_reached = finder.get_path(point, path);

				if (!is_reached)
				{
					assert(false);
					continue;
				}
				player = enemy->get_owner();
				is_attacking = true;
				army.set_path(path);
				break;
			}
			else
			{
				if (army.get_living_hero_count() == 0)
					continue;

				t_creature_array* garrison = object->get_creature_array();

				if ((garrison != NULL && army.get_living_hero_count() != 0 && !garrison->empty()
				        && !should_neutral_army_attack(army, *garrison))
				    || finder.get_existing_data(point).enemy_near)
					continue;
				if (dynamic_cast<t_owned_adv_object*>(object) != NULL)
				{
					t_adventure_path path;
					bool             is_reached = finder.get_path(point, path);

					if (!is_reached)
					{
						assert(false);
						continue;
					}
					player = object->get_owner();
					is_attacking = true;
					army.set_path(path);
					break;
				}
				else
					assert(false);
			}
		}
	}
	if (is_attacking)
	{
		if (player != NULL)
			request_player(m_map, player, false);

		t_counted_ptr<t_army_mover> mover = new t_army_mover(army.get_map_window(), &army, true, NULL);

		while (!mover->is_done())
			process_message();
		finder.clear();
		if (m_map.is_game_over() || army.is_graveyard() || army.empty())
			return;
		else
		{
			// Then it goes back to its place.
			t_adventure_path       path;
			t_adv_map_point const& start = army.get_initial_location();

			if (finder.get_path(start, path))
			{
				army.set_path(path);

				t_counted_ptr<t_army_mover> back_mover = new t_army_mover(army.get_map_window(), &army, true, NULL);

				while (!back_mover->is_done())
					process_message();
			}
			if (army.get_position() != start)
				army.t_adventure_object::move(start);
		}
	}
}

VA(0x00482ba0, 0x4)
t_adventure_path const& t_adventure_ai::get_current_path() const
{
	return m_current_path;
}

// Dead in retail (never called).
void t_adventure_ai::set_current_path(t_adventure_path const& path)
{
	m_current_path = path;
}

VA(0x00482bb0, 0x7)
float t_adventure_ai::get_ship_construction_barrier() const
{
	return m_ship_construction_barrier;
}

// Dead in retail (never called).
//
// Evidence: in the debug build the class has this function here and get_boat_cost() in the header.
// The game has none at this place: nothing calls it, or the linker has folded it.
t_material_array const& t_adventure_ai::get_ship_cost() const
{
	return m_boat_cost;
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
	if (army.empty() && army.get_army() != NULL)
		army.get_army()->destroy();
}

VA(0x00482c90, 0x514)
void t_adventure_ai::consider_building_options()
{
	t_town_list& towns = *m_current_player->get_towns();
	int          town_count = towns.size();

	if (town_count == 0)
		return;

	t_town_list::iterator          iter = towns.begin();
	t_town_list::iterator          end = towns.end();
	std::vector<t_building_option> options;
	t_material_values const&       material_values = m_current_player->get_material_values();
	std::vector<float>             town_values(town_count, 0.0f);
	int                            town_index = -1;
	float                          costs[k_town_building_count];
	float                          values[k_town_building_count];

	while (iter != end)
	{
		town_index++;

		t_counted_ptr<t_town> town = *iter++;

		if (town->has_built())
			continue;

		t_town_building building;

		std::fill(costs, costs + k_town_building_count, 0.0f);
		std::fill(values, values + k_town_building_count, 0.0f);
		for (building = t_town_building(0); building < k_town_building_count; enum_incr(building))
		{
			// Retail bug: this leaves out only what the town cannot have and yet
			// allows, that is, nothing.
			if (!town->is_legal(building) && town->is_enabled(building))
				continue;

			t_material_array cost = get_traits(town->get_type(), building).cost;

			material_values.adjust_material_values(cost);

			costs[building] = cost.get_sum();
			values[building] = get_product_value(town, building);
			if (town->has(building))
				town_values[town_index] += values[building];
		}
		apply_value_of_building_prerequisites(town, values);
		for (building = t_town_building(0); building < k_town_building_count; enum_incr(building))
		{
			if (!town->is_legal(building) || town->has(building))
				continue;

			t_building_option option;

			option.town = town;
			option.town_index = town_index;
			option.building = building;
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

		std::vector<t_building_option>::iterator position =
			std::lower_bound(sorted_options.begin(), sorted_options.end(), option, t_compare_option_values());

		sorted_options.insert(position, option);
	}

	t_material_array discretionary_funds = m_current_player->ai_get_discretionary_funds();

	for (i = 0; i < option_count; i++)
	{
		t_building_option&      option = sorted_options[i];
		t_material_array const& cost = get_traits(option.town->get_type(), option.building).cost;

		// Retail bug: nothing is built if there is just as much as the cost of one material, even
		// if both are zero.
		if (discretionary_funds > cost && !option.town->has_built() && option.town->can_build(option.building)
		    && option.town->is_enabled(option.building))
		{
			option.town->buy_building(option.building);
			discretionary_funds -= cost;
		}
	}
	m_current_player->ai_set_discretionary_funds(discretionary_funds);
}

// 1 for the town with the least value and 1.5 for the one with the greatest.
VA(0x004831b0, 0x99)
void t_adventure_ai::convert_town_values_to_scaling_factors(int count, std::vector<float>& values)
{
	float minimum = std::numeric_limits<float>::max();
	float maximum = 0;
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
		result += m_current_player->get_material_value(k_gold) * ((k_town_hall_gold - k_village_hall_gold) * k_days_in_week);
		break;
	case k_building_city_hall:
		result += m_current_player->get_material_value(k_gold) * ((k_city_hall_gold - k_village_hall_gold) * k_days_in_week);
		// no break: the City Hall gets the value of the walls, too
	case k_building_fort:
	case k_building_citadel:
	case k_building_castle:
		result += town->ai_value(true) / 100.0f;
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
		int             count = get_traits(type).growth;
		t_creature      creature(type, count);

		result += creature.ai_value();
		break;
	}
	case k_building_treasury:
		// Retail bug: the 1 should be taken from the power.
		t_player const* player = m_current_player;

		result += player->get_material_value(k_gold) * pow(1.1, 1.0 / 7.0) - 1.0;
		break;
	}
	return result;
}

// Adds to the value of each building what it opens for others.
// Retail bug: the new values are not used.
void t_adventure_ai::apply_value_of_building_prerequisites(t_town* town, float* values)
{
	float           adjusted_values[k_town_building_count];
	t_town_building building;
	int             i;

	for (i = 0; i < k_town_building_count; i++)
		adjusted_values[i] = values[i];

	for (building = t_town_building(0); building < k_town_building_count; enum_incr(building))
		ai_distribute_value_to_requirements(town, building, values, adjusted_values);
}

VA(0x00483430, 0x162)
bool t_adventure_ai::consider_alternate_destinations(bool clear_paths)
{
	if (impending_defeat())
		return false;
	if (clear_paths)
		m_path_finder.clear();

	int   index = get_map_index(m_map, m_current_army->get_position());
	float danger = (*m_danger_map)[index];

	if (danger >= 0.95f)
		return false;

	float value = 0;

	if (choose_alternate_destination(m_alternate_destination, value))
	{
		if (m_current_army_data->get_target() == m_alternate_destination)
			return false;
		m_has_alternate_destination = true;
		return true;
	}
	return false;
}

// Returns the number of steps, or -1 if the army should not go there. Retail bug: the value is
// not set. The caller finds the 600 of its limit for the movement in that place, as a float a
// tiny number above zero. So every place that can be reached counts and the army takes the
// nearest one within three steps.
VA(0x004835a0, 0x1a8)
int t_adventure_ai::calculate_value_of_alt_location(t_adv_map_point const& point, float& value)
{
	t_adventure_object* object = m_map.get_trigger_object(point, m_current_army);

	if (object == NULL || object->get_creature_array() != NULL)
		return -1;

	t_adventure_path_data const& data = m_path_finder.get_existing_data(point);
	int                          danger_index;
	int                          value_index;

	get_point_indices(point, danger_index, value_index);

	float danger = (*m_danger_map)[danger_index];
	float total_danger = danger + data.danger;

	if (total_danger >= 0.95f)
		return -1;

	float loss = total_danger * m_current_army_value;

	if (data.value - loss < 0)
		return -1;
	return data.step_count;
}

VA(0x00483750, 0x187)
bool t_adventure_ai::choose_alternate_destination(t_adv_map_point& destination, float& value)
{
	std::vector<t_adv_map_point> destinations;

	find_potential_destinations(destinations, std::_cpp_min(m_current_army->get_movement(), 6 * k_basic_terrain_cost), true);
	if (m_current_army_data->is_sleeping())
		return false;

	int best_step_count = std::numeric_limits<int>::max();
	int count = destinations.size();
	int best = -1;

	value = 0;
	for (int i = 0; i < count; i++)
	{
		float new_value;
		int   step_count = calculate_value_of_alt_location(destinations[i], new_value);

		if (step_count == -1 || step_count >= best_step_count || new_value <= 0)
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

int t_adventure_ai::get_hero_count() const
{
	return m_hero_count;
}

VA(0x004838e0, 0x264)
void t_adventure_ai::consider_caravans()
{
	if (!m_current_player->can_create_army())
		return;

	int day = m_map.get_day() % 5;

	if (day == 0)
	{
		m_unknown_168 = 0;

		t_town_list*          towns = m_current_player->get_towns();
		t_town_list           caravan_towns;
		t_town_list::iterator town_iter = towns->begin();
		t_town_list::iterator town_end = towns->end();

		while (town_iter != town_end)
		{
			t_counted_ptr<t_town> town = *town_iter++;

			if (town->has(k_building_caravan))
				caravan_towns.push_back(town);
		}
		if (caravan_towns.empty())
			return;

		std::list<t_counted_ptr<t_adv_dwelling> > const&          dwellings = m_current_player->get_dwellings();
		std::list<t_counted_ptr<t_adv_dwelling> >::const_iterator dwelling_iter = dwellings.begin();
		std::list<t_counted_ptr<t_adv_dwelling> >::const_iterator dwelling_end = dwellings.end();

		while (dwelling_iter != dwelling_end)
		{
			t_counted_ptr<t_adv_dwelling> dwelling = *(dwelling_iter++);

			consider_dwelling_caravan(dwelling, caravan_towns);
		}
		consider_town_caravans(caravan_towns);
	}
}

// Sends the garrisons, with what the towns can hire, to the town next to the army that moved last.
//
// Retail bug: the days are those of the army's way to its next town and not those of the caravan's
// way, which is at least one and a half times as long. So the caravan arrives too early.
VA(0x00483c40, 0x59e)
void t_adventure_ai::consider_town_caravans(t_town_list& towns)
{
	if (m_last_army == NULL)
		return;

	t_ai_army_data_cache* army_data = m_last_army->get_ai_data_cache();
	t_town*               destination = army_data->get_nearest_town();

	if (destination == NULL)
		return;

	t_adv_map_point destination_point;

	if (!get_adjacent_space(m_map, destination, destination_point))
		return;

	t_adventure_path_finder adventure_path_finder(m_map);
	int                     player_number = m_map.get_player_number(m_current_player->get_color());
	int                     distance = army_data->get_nearest_town_distance();
	t_town_list::iterator   iter = towns.begin();
	t_town_list::iterator   end = towns.end();
	t_adventure_path        path;

	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;
		t_adv_map_point       point; // Dead in retail (never used)

		if (town.get() == destination || town->get_ai_town_data_cache()->is_threatened() || town->empty())
			continue;

		t_counted_ptr<t_creature_array_wrapper> subject = new t_creature_array_wrapper(&m_map, player_number, k_caravan_movement);

		if (!start_object_adjacent_pathfind(adventure_path_finder, *town, *subject, k_path_search_caravan,
		                                    bound_handler(*subject, &t_creature_array_wrapper::set_position)))
			continue;
		adventure_path_finder.get_path(destination_point, path);
		if (path.size() == 0)
			continue;

		int move_cost = path[0].move_cost;

		if (distance * 1.5f > move_cost)
			continue;

		t_creature_purchaser purchaser(*town);

		purchaser.go_shopping(*town, town->get_garrison(), NULL, false);

		int                      days = (distance + k_caravan_movement - 1) / k_caravan_movement;
		t_counted_ptr<t_caravan> caravan =
			new t_caravan(&m_map, m_map.get_day() + days, town, destination, player_number);

		caravan->swap(town->get_garrison());
		m_map.add_caravan(caravan);
		m_current_player->add(caravan.get());
		town->update_state();
	}
}

// Sends all creatures of the dwelling that the player can pay to the nearest town.
VA(0x004841f0, 0x613)
void t_adventure_ai::consider_dwelling_caravan(t_counted_ptr<t_adv_dwelling> dwelling, t_town_list& towns)
{
	int                                     player_number = m_map.get_player_number(m_current_player->get_color());
	t_adventure_path_finder                 path_search(m_map);
	t_counted_ptr<t_creature_array_wrapper> subject = new t_creature_array_wrapper(&m_map, player_number, k_caravan_movement);

	if (!start_object_adjacent_pathfind(path_search, *dwelling, *subject, k_path_search_caravan,
	                                    bound_handler(*subject, &t_creature_array_wrapper::set_position)))
		return;

	t_town_list::iterator iter = towns.begin();
	t_town_list::iterator end = towns.end();
	int                   best_cost = std::numeric_limits<int>::max();
	t_counted_ptr<t_town> best_town;

	while (iter != end)
	{
		t_counted_ptr<t_town> town = *iter++;
		t_adv_map_point       point;

		if (!town->get_trigger_cell(point))
			continue;

		t_adventure_path_data const& data = path_search.get_data(point);

		if (!data.blocked_by_enemy && best_cost > data.move_cost && data.is_reached)
		{
			best_town = town;
			best_cost = data.move_cost;
		}
	}
	if (best_town.get() == NULL)
		return;

	t_creature_traits const& traits = get_traits(dwelling->get_creature_type());
	int                      population = dwelling->get_population();
	t_material_array const&  funds = m_current_player->ai_get_discretionary_funds();
	int                      count = funds / traits.cost;

	if (count > population)
		count = population;
	if (count > 0)
	{
		t_material_array cost = traits.cost * count;

		m_current_player->spend(cost);
		m_current_player->ai_set_discretionary_funds(funds - cost);
		dwelling->set_fractional_population(dwelling->get_fractional_population()
		                                    - count * t_adv_dwelling::k_population_unit);

		int                      days = (best_cost + k_caravan_movement - 1) / k_caravan_movement;
		t_counted_ptr<t_caravan> caravan =
			new t_caravan(&m_map, m_map.get_day() + days, dwelling, best_town, player_number);

		caravan->add(dwelling->get_creature_type(), count);
		m_map.add_caravan(caravan);
		m_current_player->add(caravan.get());
	}
}

// Whether the player is about to lose the game, so that no danger counts any more.
VA(0x00484810, 0x7f)
bool t_adventure_ai::impending_defeat() const
{
	int town_count = m_current_player->get_town_count();

	if (town_count <= 1)
	{
		if (town_count == 0)
		{
			if (m_map.get_standard_victory_condition())
				return true;
		}
		else
		{
			t_town*               town = *m_current_player->get_towns()->begin();
			t_ai_town_data_cache* town_data = town->get_ai_town_data_cache();

			if (town_data->is_threatened() && town_data->get_value_drop() >= 1.0f)
				return true;
		}
	}
	return m_map.get_winning_team() != k_no_team;
}

VA(0x00484890, 0x4)
bool t_adventure_ai::ignore_pathing_danger() const
{
	return m_ignore_pathing_danger;
}

VA(0x004848a0, 0x22d)
void t_adventure_ai::set_current_army(t_creature_array* army, bool build_map)
{
	m_current_army = army;
	if (army == NULL)
	{
		m_current_army_data = NULL;
		m_current_army_value = 0;
		m_current_army_object = NULL;
		return;
	}
	army->get_virtual_position(m_current_position);
	m_current_position_index = get_map_index(m_map, m_current_position);
	m_current_army_data = army->get_ai_data_cache();
	m_current_army_value = army->ai_value();
	m_current_army_object = army->get_adventure_object();
	if (build_map)
	{
		m_path_finder.clear();
		m_path_finder.set_army(army);
		build_danger_map();
	}
	m_current_danger = (*m_danger_map)[m_current_position_index];
	m_ignore_pathing_danger = m_current_danger >= 0.95f;
	if (m_logging)
	{
		m_log << format_string("< (%3d,%3d,%3d) - #%d (MPs: %d)>\n", m_current_position.row, m_current_position.column, m_current_position.level,
		                       m_move_number, m_current_army->get_movement());
		m_log.flush();
	}
}

VA(0x00484ad0, 0xe0)
bool t_adventure_ai::can_create_army() const
{
	if (!m_current_player->can_create_army())
		return false;

	t_army_array* armies = m_current_player->get_armies();

	if (armies == NULL)
		return true;

	t_army_array::iterator iter = armies->begin();
	t_army_array::iterator end = armies->end();
	int                    count = 0;

	while (iter != end)
	{
		t_counted_ptr<t_army> army = *iter++;

		if (army->get_patrol_type() != k_patrol_guard)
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

VA(0x00484bb0, 0x1e4)
t_ai_army_builder::t_ai_army_builder(t_adventure_ai const& ai, t_creature_array const& army, t_creature_array const& other,
                                     bool prefers_first)
	: m_ai(ai), m_cannot_change(false), m_prefers_first(prefers_first), m_strong_army(other.get_map(), other.get_owner()),
	  m_weak_army(army.get_map(), army.get_owner())
{
	init(army, other);
	build_initial_armies(army, other);
}

// The division to start from. An army with a patrol radius or with an importance other than
// normal is fixed: two such armies cannot change at all. With one of them, or with an army of
// only dead, both stay as they are, and the fixed army or the one beside the dead is locked
// stack by stack; both also stay as they are, without a lock, if they have more than two
// heroes together. Otherwise the stacks of both are put together, the best first; if they are
// more than seven, those in front go to the weak army, and the seven that follow to the
// strong one.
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

	add_army(army);
	add_army(other);

	int                       count = m_creatures.size();
	t_creature_list::iterator iter = m_creatures.begin();
	t_creature_list::iterator end = m_creatures.end();
	int                       strong_count = 0;
	int                       weak_count = count - t_creature_array::k_size;

	if (weak_count > 0)
	{
		strong_count = count - weak_count;
		while (weak_count--)
		{
			assert(iter != end);
			m_weak_army.swap(*iter, weak_count);
			iter++;
		}
	}
	else
		strong_count = count;
	while (strong_count--)
	{
		assert(iter != end);
		m_strong_army.swap(*iter, strong_count);
		iter++;
	}
}

VA(0x00484fe0, 0x2c7)
void t_ai_army_builder::transfer_armies(t_creature_array const& army, t_creature_array const& other)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_counted_ptr<t_creature_stack> stack;

		if (army[i].get_const_hero() != NULL)
			stack = const_cast<t_hero*>(army[i].get_const_hero());
		else
			stack = army[i].clone();

		t_counted_ptr<t_creature_stack> other_stack;

		if (other[i].get_const_hero() != NULL)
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

// Finds out which of the two armies gets the best creatures.
void t_ai_army_builder::init(t_creature_array const& army, t_creature_array const& other)
{
	if (m_prefers_first)
	{
		m_strong_old_value = army.ai_value();
		m_is_target_stronger = true;
	}
	else
	{
		float value = army.ai_value_including_dead();
		float other_value = other.ai_value_including_dead();

		if (value > other_value)
		{
			m_is_target_stronger = true;
			m_strong_old_value = value;
		}
		else
		{
			m_strong_old_value = other_value;
			m_is_target_stronger = false;
		}
	}
}

void t_ai_army_builder::add_army(t_creature_array const& army)
{
	for (int i = 0; i < t_creature_array::k_size; i++)
		add_creature(army[i]);
}

VA(0x004852b0, 0x173)
void t_ai_army_builder::add_creature(t_creature_stack const& stack)
{
	if (!merge_with_existing_data(stack))
	{
		t_counted_ptr<t_creature_stack> copy;

		if (stack.get_const_hero() != NULL)
			copy = const_cast<t_hero*>(stack.get_const_hero());
		else
			copy = stack.clone();

		t_creature_list::iterator position =
			std::lower_bound(m_creatures.begin(), m_creatures.end(), copy, t_compare_creature_value(m_ai));

		m_creatures.insert(position, copy);
	}
}

// Adds the creatures to a stack of the same ones. An empty stack needs no place either.
VA(0x00485430, 0x228)
bool t_ai_army_builder::merge_with_existing_data(t_creature_stack const& stack)
{
	// Chosen for the match, not proven: the debug build has 15 bytes here that nothing
	// reads; the names are ours.
	int  index = 0;
	bool is_hero = false;
	bool found = false;

	if (stack.get_creature_type() != k_creature_none)
	{
		t_creature_list::iterator iter = m_creatures.begin();
		t_creature_list::iterator end = m_creatures.end();

		while (iter != end)
		{
			t_counted_ptr<t_creature_stack> other = *iter;

			if (other->get_creature_type() == stack.get_creature_type())
			{
				t_creature*       creature = other->get_creature();
				t_creature const* new_creature = stack.get_const_creature();

				if (creature == NULL || new_creature == NULL)
					break;
				creature->add(*new_creature);
				m_creatures.erase(iter);

				t_creature_list::iterator position =
					std::lower_bound(m_creatures.begin(), m_creatures.end(), other, t_compare_creature_value(m_ai));

				m_creatures.insert(position, other);
				return true;
			}
			iter++;
		}
	}
	else if (stack.get_const_hero() == NULL)
		return true;
	return false;
}

VA(0x00485660, 0x188)
float t_ai_army_builder::shuffle_armies()
{
	if (m_cannot_change)
		return 0;

	bool is_done = false;

	while (!is_done)
	{
		int weak_index;
		int strong_index;

		if (find_best_swap(weak_index, strong_index))
		{
			t_counted_ptr<t_creature_stack> stack = &m_weak_army[weak_index];

			m_strong_army.swap(stack, strong_index);
			m_weak_army.swap(stack, weak_index);
		}
		else
			is_done = true;
	}
	return m_strong_army.ai_value_including_dead() - m_strong_old_value;
}

// Looks for the two stacks whose exchange helps the stronger army most. An army may not get more
// than two heroes, nor lose its last one; its first hero is worth more than all creatures.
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

			if ((old_hero_count < new_hero_count && new_hero_count > 2) || (new_hero_count == 0 && old_hero_count != 0))
			{
				m_strong_army.swap(stack, i);
				continue;
			}

			float new_value = m_strong_army.ai_value_including_dead();
			float gain = new_value - value;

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
				weak_index = j;
				strong_index = i;
				best_gain = std::numeric_limits<float>::max();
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

bool t_ai_army_builder::is_target_stronger() const
{
	return m_is_target_stronger;
}

// Dead in retail (never reached): it is switched off. Gives the artifacts of both
// armies to the first one.
//
// Evidence: the debug build has this body, and nobody calls it there. The Mac version calls an
// empty function behind build_armies in shuffle_armies and in reinforce_army, and both have an
// exception state without an action there: the list in a branch that is never taken. How it is
// switched off is our reconstruction: the name, the body and the calls are proven, but of the
// switch only its cost, 160 to 174: there both callers give the code of the game, with SP5 and with
// the compiler of the Chinese edition. A variable gives 160, a constant 159, a `return;` alone 148.
void t_ai_army_builder::swap_artifacts(t_creature_array& army, t_creature_array& other)
{
	bool is_enabled = false;

	if (!is_enabled)
		return;

	t_artifact_list artifacts;
	int             i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		build_artifact_list(army[i], artifacts);
		build_artifact_list(other[i], artifacts);
	}

	t_artifact_list::iterator artifact = artifacts.begin();
	t_artifact_list::iterator last = artifacts.end();

	while (artifact != last)
		ai_give_artifact_to_army(army, *artifact++);
}

VA(0x00485b20, 0x147)
t_adv_ai_data_cache::t_adv_ai_data_cache()
{
}

void t_adv_ai_data_cache::reset_army()
{
	m_alignment_modifiers.clear();
	m_army_values.clear();
	m_stack_values.clear();
	m_swap_values.clear();
	m_town_values.clear();
	m_distance_maps.clear();
	m_combat_values.clear();
	m_combat_losses.clear();
}

void t_adv_ai_data_cache::reset_player()
{
	m_danger_points.clear();
	m_value_points.clear();
}

void t_adv_ai_data_cache::reset_danger()
{
	m_danger_points.clear();
}

VA(0x00485c70, 0x54)
float t_adv_ai_data_cache::get_ai_value(t_creature_stack const* stack)
{
	typedef std::map<t_creature_stack const*, float> t_value_map;

	t_value_map::value_type                value(stack, 0);
	std::pair<t_value_map::iterator, bool> result = m_stack_values.insert(value);

	if (result.second)
		result.first->second = stack->ai_value();
	return result.first->second;
}

// Dead in retail (never called): only get_distance_points() calls it, which is dead as well.
//
// Evidence: size and all 20 calls are those of the debug build. Chosen for the match, not proven:
// the type of the search, which nothing else sets, and that the distance is move_cost.
void t_adv_ai_data_cache::build_distance_points(t_adventure_map& map, t_distance_map_info& info,
                                                t_adv_map_point const& position, int movement, t_creature_array* army)
{
	info.points.clear();
	info.position = position;
	info.movement = movement;

	int                        max_movement = army->get_max_movement();
	int                        max_distance = max_movement * 2;
	std::list<t_adv_map_point> cells;
	t_adventure_path_finder    finder(map);

	finder.set_army(army);
	finder.set_path_type(k_path_search_unknown_10);
	finder.seed_position(cells, max_distance);
	info.points.resize(cells.size());

	int i = 0;

	for (std::list<t_adv_map_point>::iterator iter = cells.begin(); iter != cells.end(); ++iter)
	{
		t_adv_map_point const&       cell = *iter;
		t_adventure_path_data const& data = finder.get_data(cell);
		t_distance_point&            point = info.points[i++];

		point.index = get_map_index(map, cell);
		point.distance = data.move_cost;
	}
}

// Dead in retail (never called): only mark_army_on_distance_map() calls it, which is dead as well.
//
// Evidence: size and all 12 calls are those of the debug build.
std::vector<t_adv_ai_data_cache::t_distance_point> const&
t_adv_ai_data_cache::get_distance_points(t_adventure_map* map, t_adv_map_point const& position, int movement,
                                         t_creature_array* army)
{
	typedef std::map<t_creature_array const*, t_distance_map_info> t_info_map;

	t_info_map::value_type                value(army, t_distance_map_info());
	std::pair<t_info_map::iterator, bool> result = m_distance_maps.insert(value);
	t_distance_map_info&                  info = result.first->second;

	if (result.second)
		build_distance_points(*map, info, position, movement, army);
	else if (info.position != position || info.movement != movement)
		build_distance_points(*map, result.first->second, position, movement, army);
	return result.first->second.points;
}

VA(0x00485cd0, 0x2d0)
std::list<t_adv_map_point> const& t_adv_ai_data_cache::get_danger_points(t_adventure_map* map, t_creature_array* army)
{
	typedef std::map<t_creature_array const*, std::list<t_adv_map_point> > t_point_map;

	t_point_map::value_type                value(army, std::list<t_adv_map_point>());
	std::pair<t_point_map::iterator, bool> result = m_danger_points.insert(value);

	if (result.second)
	{
		std::list<t_adv_map_point>& points = result.first->second;
		t_adventure_path_finder     path_finder(*map);

		path_finder.set_army(army);
		if (army->get_patrol_type() == k_patrol_guard)
			path_finder.set_path_type(k_path_search_guard_danger);
		else
			path_finder.set_path_type(k_path_search_danger);

#line 3740
		PROFILE_BLOCK("t_adv_ai_data_cache::get_danger_points() generating points");

		path_finder.seed_position(points, army->get_max_movement() + 400);
	}
	return result.first->second;
}

// The cells that take the value of the object on the map of the values, worked out once for
// each object and kept. The search for them starts at the object if it fills one cell. For a
// larger one it starts at every open cell beside a trigger cell from which a step in that
// direction sets something off, and the place of the object itself comes into the list too.
// From there the search goes on without a limit of movement.
VA(0x00485fb0, 0x555)
std::list<t_adv_map_point> const& t_adv_ai_data_cache::get_value_points(t_adventure_map* map, t_adventure_object const* object,
                                                                        t_player* player)
{
	typedef std::map<t_adventure_object const*, std::list<t_adv_map_point> > t_point_map;

	static t_map_point_2d const* offsets = get_direction_offsets();

	t_point_map::value_type                value(object, std::list<t_adv_map_point>());
	std::pair<t_point_map::iterator, bool> result = m_value_points.insert(value);
	t_adventure_path_point                 start(t_adv_map_point(-1, -1, -1, false));

	start.move_cost = 0;
	start.barrier = 0;
	start.danger = 0;
	start.adjusted_move_cost = 0;
	start.blocked_by_enemy = false;
	start.step_count = 0;
	start.movement_left = std::numeric_limits<unsigned int>::max();
	if (result.second)
	{
		t_value_pathfinding_subject subject(map, object, map->get_player_number(player->get_color()));
		t_adventure_path_finder     path_finder(*map);

		path_finder.set_army(&subject);
		path_finder.set_path_type(k_path_search_value);

		t_footprint const& footprint = object->get_footprint();
		t_map_point_2d     size = footprint.get_size();

		if (size.row != 1 || size.column != 1)
		{
			t_level_map_point_2d origin = map->get_object_pos(object->get_map_id());
			t_adv_map_point      neighbor;
			t_map_point_2d       cell;

			result.first->second.push_back(t_adv_map_point(origin, false));
			for (cell.row = 0; cell.row < size.row; cell.row++)
			{
				for (cell.column = 0; cell.column < size.column; cell.column++)
				{
					if (!footprint.is_trigger_cell(cell))
						continue;
					for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
					{
						neighbor = t_adv_map_point(origin + cell + offsets[direction], false);
						if (!map->is_valid(neighbor) || !map->is_open(neighbor, subject))
							continue;
						if (map->get_trigger_object(neighbor, t_direction((direction - 4) & 7), NULL) == NULL)
							continue;
						start.state = map->is_ocean(neighbor) ? k_army_path_at_sea : k_army_path_on_land;
						path_finder.push(neighbor, start, 0, 0, 0, k_army_path_keep_state);
						result.first->second.push_back(neighbor);
					}
				}
			}
		}
		else
			result.first->second.push_back(object->get_position());
		path_finder.seed_position(result.first->second, k_unlimited_movement);
	}
	return result.first->second;
}

// Dead in retail (never called): only the stacks and the towns are asked for.
float t_adv_ai_data_cache::get_ai_value(t_creature_array const* army)
{
	typedef std::map<t_creature_array const*, float> t_value_map;

	t_value_map::value_type                value(army, 0);
	std::pair<t_value_map::iterator, bool> result = m_army_values.insert(value);

	if (result.second)
		result.first->second = army->ai_value();
	return result.first->second;
}

// Only expanded in the game.
float t_adv_ai_data_cache::get_ai_value(t_town const* town)
{
	typedef std::map<t_town const*, float> t_value_map;

	t_value_map::value_type                value(town, 0);
	std::pair<t_value_map::iterator, bool> result = m_town_values.insert(value);

	if (result.second)
		result.first->second = town->ai_value(false);
	return result.first->second;
}

// Dead in retail (never called).
void t_adv_ai_data_cache::reset_ai_value(t_creature_stack const* stack)
{
	m_stack_values.erase(stack);
}

// Dead in retail (never called).
void t_adv_ai_data_cache::reset_ai_value(t_creature_array const* army)
{
	m_army_values.erase(army);
}

// Dead in retail (never called).
void t_adv_ai_data_cache::reset_ai_value(t_town const* town)
{
	m_town_values.erase(town);
}

VA(0x00486530, 0x1ca)
float t_adv_ai_data_cache::value_of_creature_swap(t_adventure_ai const& ai, t_creature_array const& left,
                                                  t_creature_array const& right)
{
	t_creature_array_pair                       key(&left, &right);
	t_pair_value_map::value_type                value(key, 0);
	std::pair<t_pair_value_map::iterator, bool> result = m_swap_values.insert(value);

	if (result.second)
	{
		t_ai_army_builder builder(ai, left, right, false);

		result.first->second = builder.shuffle_armies();
	}
	return result.first->second;
}

// Dead in retail (never called).
float t_adv_ai_data_cache::value_of_combat(t_creature_array const& attacker, t_creature_array const& defender)
{
	t_creature_array_pair                       key(&attacker, &defender);
	t_pair_value_map::value_type                value(key, 0);
	std::pair<t_pair_value_map::iterator, bool> result = m_combat_values.insert(value);

	if (result.second)
		result.first->second = ::value_of_combat(&attacker, &defender);
	return result.first->second;
}

VA(0x004867b0, 0x67)
float t_adv_ai_data_cache::value_lost_in_combat(t_creature_array const& attacker, t_creature_array const& defender,
                                                bool at_attacker)
{
	t_creature_array_pair                       key(&attacker, &defender);
	t_pair_value_map::value_type                value(key, 0);
	std::pair<t_pair_value_map::iterator, bool> result = m_combat_losses.insert(value);

	if (result.second)
		result.first->second = ::value_lost_in_combat(&attacker, &defender, at_attacker);
	return result.first->second;
}

DATA_AT(0x00a4fee0)
static int k_relationship_modifiers[] = { 0, -1, -2, -5 }; // by t_alignment_relationship

// What the mixture of alignments in the army does to the morale of each.
VA(0x00486820, 0x172)
t_int_array<k_town_type_count> const& t_adv_ai_data_cache::get_alignment_modifiers(t_creature_array const* army)
{
	typedef std::map<t_creature_array const*, t_int_array<k_town_type_count> > t_modifier_map;

	t_int_array<k_town_type_count>            modifiers;
	t_modifier_map::value_type                value(army, modifiers);
	std::pair<t_modifier_map::iterator, bool> result = m_alignment_modifiers.insert(value);

	if (result.second)
	{
		std::bitset<k_town_type_count> alignments;
		bool                           has_undead = false;
		t_town_type                    town;

		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature_stack const& stack = (*army)[i];

			if (stack.get_number() == 0)
				continue;
			alignments.set(stack.get_alignment());
			if (stack.is_undead())
				has_undead = true;
		}
		for (town = t_town_type(0); town < k_town_type_count; enum_incr(town))
		{
			if (alignments[town])
			{
				int         modifier = 1;
				t_town_type other;

				for (other = t_town_type(0); other < k_town_type_count; enum_incr(other))
				{
					if (alignments[other])
						modifier += k_relationship_modifiers[get_alignment_relationship(town, other)];
				}
				if (has_undead && town != k_town_death)
					modifier -= 2;
				result.first->second[town] = modifier;
			}
		}
	}
	return result.first->second;
}

VA(0x004869a0, 0x14)
int t_adv_ai_data_cache::get_alignment_modifier(t_creature_array const* army, t_town_type alignment)
{
	t_int_array<k_town_type_count> const& modifiers = get_alignment_modifiers(army);

	return modifiers[alignment];
}

// The creatures that the town has for hire. If it can build, the ones of the dwellings that
// it could build today too.
VA(0x004869c0, 0x3a3)
void get_town_production_options(t_town const* town, std::vector<t_production_option>& options, int discount,
                                 bool use_dwellings, bool can_build)
{
	t_town_building building;

	for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
	{
		bool has_building = town->has(building);
		bool must_build = can_build && !has_building && town->can_build(building) && town->is_enabled(building);

		if (must_build || (use_dwellings && has_building))
		{
			t_building_traits const& traits = get_traits(town->get_type(), building);
			t_creature_type          type = traits.creature;
			t_creature_traits const& creature = get_traits(type);
			t_material_array const&  cost = creature.cost;
			int                      count = 0;
			// Chosen for the match, not proven: the debug build has 7 bytes here that nothing
			// reads; the names are ours.
			int                      index = 0;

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
				option.hero = NULL;
				option.value = creature.experience;
				option.total_value = option.value * count;
				option.cost = cost;
				option.cost[k_gold] = ((100 - discount) * option.cost[k_gold] + 50) / 100;
				if (must_build)
					option.building_cost = &traits.cost;
				else
					option.building_cost = NULL;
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
	if (!options.empty() && count != 0)
	{
		std::sort(options.begin(), options.end(), t_production_value_order());

		int                                        i = 0;
		std::vector<t_production_option>::iterator option = options.begin();
		std::vector<t_production_option>::iterator last = options.end();

		while (option != last)
		{
			i++;
			if (i > count)
			{
				options.erase(option, options.end());
				break;
			}
			option++;
		}
	}
}

VA(0x00486f80, 0x2e7)
bool shuffle_armies(t_adventure_ai const& ai, t_creature_array& left, t_creature_array& right, bool& is_left_stronger,
                    bool destroy_empty)
{
	t_ai_army_builder builder(ai, left, right, false);
	float             gain = builder.shuffle_armies();

	if (gain > 0)
	{
		if (builder.is_target_stronger())
		{
			builder.build_armies(left, right);
			builder.swap_artifacts(left, right);
			if (destroy_empty && right.empty() && right.get_army() != NULL)
				right.get_army()->destroy();
			is_left_stronger = true;
			return true;
		}
		else
		{
			builder.build_armies(right, left);
			builder.swap_artifacts(right, left);
			if (destroy_empty && left.empty() && left.get_army() != NULL)
				left.get_army()->destroy();
			is_left_stronger = false;
			return true;
		}
	}
	return false;
}

VA(0x00487270, 0x235)
void reinforce_army(t_adventure_ai const& ai, t_creature_array& army, t_creature_array& other)
{
	t_ai_army_builder builder(ai, army, other, true);
	float             gain = builder.shuffle_armies();

	if (gain > 0)
	{
		builder.build_armies(army, other);
		builder.swap_artifacts(army, other);
		if (other.empty() && other.get_army() != NULL && !other.is_boat())
			other.get_army()->destroy();
	}
}

VA(0x004874b0, 0x25a)
t_creature_purchaser::t_creature_purchaser(t_town const& town, t_creature_array const& army, t_creature_array const* other,
                                           bool can_build, bool can_hire_heroes)
	: m_can_hire_heroes(can_hire_heroes), m_original_army(&army), m_original_other(other), m_purchased_building(k_building_none),
	  m_purchased_hero(NULL), m_uses_discretionary_funds(false)
{
	t_recruitment_discount_scanner scanner(town);

	m_discount = scanner.get_discount();
	m_has_built = !can_build || town.has_built();
	m_map = town.get_map();
	m_player = town.get_owner();
	m_funds = m_player->get_funds();
	m_army = ai_deep_copy_of_creature_array_minus_hero(army);
	if (other != NULL)
		m_other = ai_deep_copy_of_creature_array_minus_hero(*other);
	calculate_town_purchase_options(town);
}

VA(0x00487820, 0x1bc)
t_creature_purchaser::t_creature_purchaser(t_town const& town)
	: m_can_hire_heroes(false), m_original_other(NULL), m_has_built(true), m_purchased_building(k_building_none), m_purchased_hero(NULL),
	  m_uses_discretionary_funds(true)
{
	m_discount = 0;
	m_original_army = &town.get_garrison();
	m_map = town.get_map();
	m_player = town.get_owner();
	m_funds = m_player->ai_get_discretionary_funds();
	m_army = ai_deep_copy_of_creature_array_minus_hero(*m_original_army);
	calculate_town_purchase_options(town);
}

VA(0x004879e0, 0x154)
t_creature_purchaser::t_creature_purchaser(t_adv_dwelling const& dwelling, t_creature_array const& army)
	: m_original_army(&army), m_original_other(NULL), m_purchased_building(k_building_none), m_purchased_hero(NULL), m_uses_discretionary_funds(false)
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
	t_adventure_map* map = m_map;

	if (map != NULL)
	{
		int count = m_default_heroes.size();

		for (int i = 0; i < count; i++)
			map->free_hero_usage(m_default_heroes[i].biography_id, m_default_heroes[i].portrait_id);
	}
}

t_material_array const& t_creature_purchaser::get_cost() const
{
	return m_cost;
}

VA(0x00487d10, 0x77)
void t_creature_purchaser::calculate_town_purchase_options(t_town const& town)
{
	m_options.clear();
	get_town_production_options(&town, m_options, m_discount, true, !m_has_built);
	if (m_can_hire_heroes)
		calculate_tavern_options(town);
}

VA(0x00487d90, 0x35c)
void t_creature_purchaser::calculate_dwelling_purchase_options(t_adv_dwelling const& dwelling)
{
	t_creature_traits const& traits = get_traits(dwelling.get_creature_type());

	m_options.clear();

	t_production_option option;

	option.type = dwelling.get_creature_type();
	option.building_cost = NULL;
	option.building = k_building_none;
	option.value = t_creature(option.type, 1).ai_value();
	option.count = dwelling.get_population();
	option.cost = traits.cost;
	option.hero = NULL;
	option.cost[k_gold] = ((100 - m_discount) * option.cost[k_gold] + 50) / 100;
	option.total_value = option.count * option.value;
	m_options.push_back(option);
}

VA(0x004880f0, 0x52c)
void t_creature_purchaser::calculate_tavern_options(t_town const& town)
{
	bool has_tavern = town.has(k_building_tavern);

	if (!has_tavern
	    && (m_has_built || town.get_tavern_delay() != 0 || !town.can_buy(k_building_tavern)
	            || !town.is_enabled(k_building_tavern)))
		return;
	if (m_army->get_hero_count() != 0)
		return;

	// Two heroes in the first week, one more each week, four at most.
	int max_hero_count = (town.get_map()->get_day() + 1) / k_days_in_week + 2;

	if (max_hero_count > 4)
		max_hero_count = 4;

	int hero_count = town.get_ai()->get_hero_count();

	if (hero_count >= max_hero_count)
		return;
	if (town.get_tavern_delay() == 0
	    && (m_army->can_add_hero() || (m_other.get() != NULL && m_other->can_add_hero())))
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			if ((*m_army)[i].get_const_hero() != NULL)
				return;
		}

		t_material_array const* building_cost;

		if (has_tavern)
			building_cost = NULL;
		else
			building_cost = &get_traits(town.get_type(), k_building_tavern).cost;

		int costs[k_hero_class_basic_count];

		get_hero_hiring_cost(town.get_type(), costs);
		for (t_hero_class hero_class = t_hero_class(0); hero_class < k_hero_class_basic_count; enum_incr(hero_class))
		{
			int const& cost = costs[hero_class];

			if (cost == 0 || m_funds[k_gold] < cost)
				continue;

			// Retail bug: if the map allows no hero of this class and sex, the list is empty
			// and the choice divides by zero.
			std::vector<t_default_hero> heroes =
				random(0, 1) == 0 ? m_map->get_unused_heroes(hero_class, true) : m_map->get_unused_heroes(hero_class, false);
			int                         selected = random(0, heroes.size() - 1);
			t_default_hero const&       default_hero = heroes[selected];
			t_counted_ptr<t_hero>       hero = m_map->create_hero(default_hero, get_alignment(hero_class));
			t_production_option         option;

			option.type = k_creature_none;
			option.hero = hero;
			option.count = 1;
			option.total_value = hero->ai_value() + k_hero_bonus;
			option.value = option.total_value;
			option.cost[k_gold] = cost;
			option.building_cost = building_cost;
			option.building = k_building_tavern;
			m_hero_stacks.push_back(hero);
			m_default_heroes.push_back(default_hero);
			m_options.push_back(option);
		}
	}
}

// Retail bug: apply_charges pays before save_cost knows the cost. So what the computer buys at once
// in a town is free: for a garrison, for an army that is there and for a town's caravan. What it
// buys with pay_later and in dwellings is paid.
VA(0x00488650, 0x169)
void t_creature_purchaser::go_shopping(t_town& town, t_creature_array& army, t_creature_array* other, bool pay_later)
{
	float value = 0;

	do
	{
		value = do_best_purchase();
	} while (value > 0);
	army.swap_creatures(*m_army);
	if (other != NULL)
		other->swap_creatures(*m_other);
	if (!pay_later)
		apply_charges(town);
	save_cost();
	town.update_state();
	if (army.get_adventure_object() != NULL)
		army.get_adventure_object()->update_state();
	if (other != NULL && other->get_adventure_object() != NULL)
		other->get_adventure_object()->update_state();
}

void t_creature_purchaser::save_cost()
{
	if (m_uses_discretionary_funds)
		m_cost = m_player->ai_get_discretionary_funds() - m_funds;
	else
		m_cost = m_player->get_funds() - m_funds;
}

// Evidence: the debug build asks for the content of the iterator where it steps on.
VA(0x004887c0, 0x10f)
void t_creature_purchaser::apply_charges(t_town& town)
{
	t_adventure_map* map = town.get_map();

	if (m_purchased_hero != NULL)
	{
		town.set_tavern_delay(k_days_in_week);
		map->record_hero_usage(m_purchased_hero->get_biography_id(), m_purchased_hero->get_portrait_id());
	}
	if (m_purchased_building != k_building_none)
	{
		town.create_building(m_purchased_building);
		town.apply_building_delay();
	}
	if (m_uses_discretionary_funds)
		m_player->ai_spend_discretionary(m_cost);
	else
		m_player->spend(m_cost);

	std::map<t_creature_type, int>::iterator iter = m_hired_creatures.begin();
	std::map<t_creature_type, int>::iterator end = m_hired_creatures.end();

	while (iter != end)
	{
		town.adjust_population(get_traits(iter->first).dwelling - k_building_dwelling_1, -iter->second);
		*iter++;
	}
}

VA(0x004888d0, 0x17f)
void t_creature_purchaser::go_shopping(t_adv_dwelling& dwelling, t_creature_array& army)
{
	float value = 0;

	do
	{
		value = do_best_purchase();
	} while (value > 0);
	army.swap_creatures(*m_army);
	m_player->set_funds(m_funds);

	std::map<t_creature_type, int>::iterator iter = m_hired_creatures.begin();
	std::map<t_creature_type, int>::iterator end = m_hired_creatures.end();

	while (iter != end)
	{
		dwelling.set_fractional_population(dwelling.get_fractional_population()
		                                   - iter->second * t_adv_dwelling::k_population_unit);
		*iter++;
	}
	save_cost();
	dwelling.update_state();
	if (army.get_adventure_object() != NULL)
		army.get_adventure_object()->update_state();
}

VA(0x00488a50, 0x33)
float t_creature_purchaser::query_shopping_value()
{
	float result = 0;

	do
	{
		float value = do_best_purchase();

		if (value > 0)
			result += value;
		else
			break;
	} while (true);
	return result;
}

VA(0x00488a90, 0x76d)
float t_creature_purchaser::do_best_purchase()
{
	std::vector<t_production_option>::iterator iter = m_options.begin();
	std::vector<t_production_option>::iterator end = m_options.end();
	std::vector<t_production_option>::iterator best_option;
	float                                      best_rate = 0;
	int                                        best_index = -1;
	int                                        best_count = 0;
	float                                      best_value = 0;
	int                                        day = m_map->get_day();

	while (iter != end)
	{
		t_production_option& option = *iter;

		if (m_purchased_hero != NULL && option.hero != NULL) // only one hero
		{
			iter++;
			continue;
		}

		t_material_array total_cost = option.cost * option.count; // Dead in retail (never read)

		if (option.building_cost != NULL && m_has_built)
		{
			iter++;
			continue;
		}

		int count;

		if (option.building_cost != NULL)
		{
			// Retail bug: nothing is bought if there is just as much as that of one
			// material, even if both are zero.
			if (m_funds > *option.building_cost)
				count = (m_funds - *option.building_cost) / option.cost;
			else
				count = 0;
		}
		else
			count = m_funds / option.cost;
		if (count > option.count)
			count = option.count;
		if (count > 0)
		{
			t_material_array cost = option.cost * count;

			if (option.building_cost != NULL)
				cost += *option.building_cost;

			float                           price = m_player->get_material_values().adjust_material_values(cost).get_sum();
			t_counted_ptr<t_creature_stack> stack;

			if (option.type == k_creature_none)
				stack = option.hero;
			else
			{
				stack = new t_creature(option.type, count);
				stack->process_new_day(NULL, false, NULL, day);
			}

			float old_value = m_army->ai_value();
			bool  tried_empty_place = false;

			for (int i = 0; i < t_creature_array::k_size; i++)
			{
				t_creature_stack& place = (*m_army)[i];
				bool              is_empty = place.get_creature_type() == k_creature_none && place.get_const_hero() == NULL;
				bool              can_add = place.can_add(option.type);

				// What stands there goes to the other army.
				if (is_empty || (!can_add && m_other.get() != NULL && m_other->can_add(place.get_creature_type())))
				{
					if (is_empty)
					{
						if (tried_empty_place)
							continue;
						tried_empty_place = true;
					}
					m_army->swap(stack, i);

					float value = m_army->ai_value() - old_value;
					float rate = value / price;

					if (best_index == -1 || rate > best_rate)
					{
						best_rate = rate;
						best_index = i;
						best_value = value;
						best_option = iter;
						best_count = count;
					}
					m_army->swap(stack, i);
				}
				else if (can_add)
				{
					t_counted_ptr<t_creature_stack> joined;

					if (place.get_const_hero() != NULL)
						joined = t_counted_ptr<t_creature_stack>(&place);
					else
					{
						joined = place.clone();

						t_creature* creature = joined->get_creature();

						assert(creature != NULL);
						creature->add(*stack->get_creature());
					}
					m_army->swap(joined, i);

					float value = m_army->ai_value() - old_value;
					float rate = value / price;

					if (best_index == -1 || rate > best_rate)
					{
						best_rate = rate;
						best_index = i;
						best_value = value;
						best_option = iter;
						best_count = count;
					}
					m_army->swap(joined, i);
				}
			}
		}
		iter++;
	}
	if (best_index != -1 && best_value > 0)
		execute_best_purchase(best_option, best_index, best_count, day);
	else
		best_value = 0;
	return best_value;
}

VA(0x00489230, 0x330)
void t_creature_purchaser::execute_best_purchase(std::vector<t_production_option>::iterator iter, int index, int count, int day)
{
	if (index != -1)
	{
		t_production_option& option = *iter;

		if (option.building_cost != NULL)
		{
			m_has_built = true;
			m_funds -= *option.building_cost;
			m_purchased_building = option.building;
		}
		m_funds -= option.cost * count;

		t_counted_ptr<t_creature_stack> stack;

		if (option.type != k_creature_none)
		{
			stack = new t_creature(option.type, count);
			stack->process_new_day(NULL, false, NULL, day);

			t_creature_stack& place = (*m_army)[index];
			t_creature*       creature = place.get_creature();

			if (place.can_add(option.type) && creature != NULL)
				creature->add(*stack->get_creature());
			else
			{
				m_army->swap(stack, index);
				if (m_other.get() != NULL)
					m_other->add(stack, t_creature_array::k_any_slot);
			}
			option.count -= count;
			m_hired_creatures[option.type] += count;
		}
		else
		{
			m_purchased_hero = option.hero;
			stack = m_purchased_hero;
			stack->process_new_day(NULL, false, NULL, day);
			m_army->swap(stack, index);
			if (m_other.get() != NULL)
				m_other->add(stack, t_creature_array::k_any_slot);
		}
		if (option.count == 0)
			m_options.erase(iter);
		else
			option.total_value = option.value * option.count;
	}
}

VA(0x00489560, 0x390)
float value_of_reinforcement(t_town const* town, t_creature_array const& army, t_creature_array const& other)
{
	t_ai_army left(town->get_map(), town->get_owner());
	t_ai_army right(town->get_map(), town->get_owner());

	left.copy_extra_properties(army);
	right.copy_extra_properties(other);
	assert(town != NULL);

	t_ai_army_builder builder(town->get_map()->get_ai(), army, other, true);
	float             value = builder.shuffle_armies();

	builder.build_armies(left, right);

	t_creature_purchaser purchaser(*town, left, &right, true, true);

	float gain = value + purchaser.query_shopping_value();

	return gain;
}

VA(0x004898f0, 0x88)
void supplement_army(t_town& town, t_creature_array& army, t_creature_array& other)
{
	t_creature_purchaser purchaser(town, army, &other, true, true);

	purchaser.go_shopping(town, army, &other, false);
}

VA(0x00489980, 0x198)
float value_of_combat(t_creature_array const* attacker, t_creature_array const* defender)
{
	t_creature_array*    armies[k_combat_side_count] = { const_cast<t_creature_array*>(attacker),
	                                                     const_cast<t_creature_array*>(defender) };
	t_combat_escape_data escape_data;

	escape_data.find_towns(armies[k_combat_side_attacker]->get_map(), armies, armies[k_combat_side_defender]->get_position(),
	                       NULL, NULL);

	t_simulated_combat combat(*armies[k_combat_side_attacker], armies[k_combat_side_attacker]->get_owner(),
	                          attacker->get_magic_dampener_bonus(), *armies[k_combat_side_defender],
	                          armies[k_combat_side_defender]->get_owner(), defender->get_magic_dampener_bonus(),
	                          *armies[k_combat_side_attacker]->get_map(), armies[k_combat_side_defender]->get_position(), NULL,
	                          escape_data);

	set_combat_effectiveness(combat, *armies[k_combat_side_attacker], *armies[k_combat_side_defender]);
	combat.run();
	return combat.query_combat_value();
}

VA(0x00489b40, 0x1bc)
float value_lost_in_combat(t_creature_array const* attacker, t_creature_array const* defender, bool at_attacker)
{
	t_creature_array*    armies[k_combat_side_count] = { const_cast<t_creature_array*>(attacker),
	                                                     const_cast<t_creature_array*>(defender) };
	t_adv_map_point      position = at_attacker ? attacker->get_position() : defender->get_position();
	t_combat_escape_data escape_data;

	escape_data.find_towns(armies[k_combat_side_attacker]->get_map(), armies, position, NULL, NULL);

	t_simulated_combat combat(*armies[k_combat_side_attacker], armies[k_combat_side_attacker]->get_owner(),
	                          attacker->get_magic_dampener_bonus(), *armies[k_combat_side_defender],
	                          armies[k_combat_side_defender]->get_owner(), defender->get_magic_dampener_bonus(),
	                          *armies[k_combat_side_attacker]->get_map(), position, NULL, escape_data);

	set_combat_effectiveness(combat, *armies[k_combat_side_attacker], *armies[k_combat_side_defender]);
	combat.run();
	return combat.query_value_drop();
}

// It does not call set_combat_effectiveness as the two functions above do, so what
// t_simulated_combat draws by chance stays: each side fights with 85 to 115 percent of its
// strength, and a town has no advantage. With the same threat a town may hire creatures or not.
VA(0x00489d00, 0x2b4)
bool survives_combat_series(t_creature_array* army, std::list<t_creature_array*>* enemies, float& value)
{
	std::list<t_creature_array*>::iterator iter = enemies->begin();
	std::list<t_creature_array*>::iterator end = enemies->end();
	int                                    magic_dampener = army->get_magic_dampener_bonus();
	t_owned_ptr<t_creature_array>          copy(ai_deep_copy_of_creature_array(*army));
	t_creature_array*                      armies[k_combat_side_count];

	armies[k_combat_side_attacker] = copy.get();

	float start_value = copy->ai_value();

	while (iter != end)
	{
		t_creature_array* enemy_army = *iter++;

		armies[k_combat_side_defender] = enemy_army;

		t_combat_escape_data escape_data;

		escape_data.find_towns(armies[k_combat_side_attacker]->get_map(), armies, armies[k_combat_side_defender]->get_position(), NULL,
		                       NULL);

		t_simulated_combat combat(*copy, copy->get_owner(), magic_dampener, *enemy_army, enemy_army->get_owner(),
		                          enemy_army->get_magic_dampener_bonus(), *army->get_map(), enemy_army->get_position(), NULL, escape_data);

		combat.run();
		combat.update_attacking_force();
		if (!copy->is_alive())
		{
			value = 1;
			return false;
		}
	}

	float end_value = copy->ai_value();

	if (end_value == 0)
	{
		value = 1;
		return false;
	}
	value = 1 - end_value / start_value;
	return true;
}

VA(0x00489fc0, 0x179)
std::auto_ptr<t_creature_array> ai_copy_of_creature_array(t_creature_array const& army)
{
	std::auto_ptr<t_creature_array> result(new t_ai_army(army.get_map(), army.get_owner()));

	result->set_ai_data_cache(army.get_ai_data_cache());
	result->set_patrol_type(army.get_patrol_type());
	result->set_patrol_radius(army.get_patrol_radius());
	result->set_initial_location(army.get_initial_location());
	for (int i = 0; i < t_creature_array::k_size; i++)
		result->add(const_cast<t_creature_stack*>(&army[i]), i);
	return result;
}

VA(0x0048a140, 0x2ac)
std::auto_ptr<t_creature_array> ai_deep_copy_of_creature_array(t_creature_array const& army)
{
	std::auto_ptr<t_creature_array>     result(new t_ai_army(army.get_map(), army.get_owner()));
	t_counted_ptr<t_ai_army_data_cache> data_cache(new t_ai_army_data_cache);

	*data_cache = *army.get_ai_data_cache();
	result->set_ai_data_cache(data_cache);
	result->set_patrol_type(army.get_patrol_type());
	result->set_patrol_radius(army.get_patrol_radius());
	result->set_initial_location(army.get_initial_location());
	for (int i = 0; i < t_creature_array::k_size; i++)
		result->add(army[i].clone(), i);
	return result;
}

VA(0x0048a3f0, 0x2d0)
std::auto_ptr<t_creature_array> ai_deep_copy_of_creature_array_minus_hero(t_creature_array const& army)
{
	std::auto_ptr<t_creature_array>     result(new t_ai_army(army.get_map(), army.get_owner()));
	t_counted_ptr<t_ai_army_data_cache> data_cache(new t_ai_army_data_cache);

	*data_cache = *army.get_ai_data_cache();
	result->set_ai_data_cache(data_cache);
	result->set_patrol_type(army.get_patrol_type());
	result->set_patrol_radius(army.get_patrol_radius());
	result->set_initial_location(army.get_initial_location());
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_const_hero();

		if (hero != NULL)
			result->add(const_cast<t_hero*>(hero), i);
		else
			result->add(army[i].clone(), i);
	}
	return result;
}
