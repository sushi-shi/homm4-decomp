#include "precompiled.h"

#include "adventure_path_finder.h"

#include <algorithm>
#include <limits>

#include "adventure_ai.h"
#include "adventure_map.h"
#include "adventure_object.h"
#include "adventure_tile.h"
#include "angle.h"
#include "army.h"
#include "creature_array.h"
#include "enum_operators.h"
#include "format_string.h"
#include "hero.h"
#include "player.h"
#include "profile.h"
#include "streambuf_operators.h"

// One step of the search from one cell to the next.
struct t_path_step
{
	t_path_step()
	{
	}

	t_adventure_path_point  from;
	t_adventure_path_point  to;
	t_direction             direction;
	bool                    trigger_is_known;
	t_adventure_object*     trigger; // that the step sets off
	t_adventure_tile const* tile;    // of the cell to
};

static int const k_enemy_penalty = std::numeric_limits<int>::max(); // for the first cell in the reach of an enemy

static int const k_good_road_cost = 75; // of a step on any road but one of dirt, and on a bridge

// The game shows no danger that is farther away, in cells. The name is ours.
static int const k_max_shown_danger_radius = 3;

// How long a detour is as bad as a barrier of 1 and as a danger of 1; a cell of a dirt road
// is k_basic_terrain_cost.
static float const          k_barrier_weight = 10.0f;
static float const          k_danger_weight = 1500.0f;
static unsigned short const k_path_data_version = 0;
static unsigned short const k_path_version = 0;
static unsigned short const k_path_point_version = 0;

namespace
{
	void copy_enemy_data(t_adventure_path_data const& source, t_adventure_path_data& dest)
	{
		dest.enemy_near = source.enemy_near;
		dest.enemy_direction = source.enemy_direction;
		dest.enemy_distance = source.enemy_distance;
		dest.enemy_can_attack = source.enemy_can_attack;
		dest.visible_enemy_near = source.visible_enemy_near;
		dest.visible_enemy_direction = source.visible_enemy_direction;
		dest.visible_enemy_distance = source.visible_enemy_distance;
		dest.visible_enemy_can_attack = source.visible_enemy_can_attack;
	}

	// The enemy and enemy_can_attack are not saved.
	VA(0x004fd680, 0x3f4)
	bool write_path_data(std::streambuf& stream, t_adventure_path_data const& data)
	{
		put<unsigned short>(stream, k_path_data_version);
		put<t_direction>(stream, data.direction);
		put<t_direction>(stream, data.enemy_direction);
		put<t_direction>(stream, data.visible_enemy_direction);
		put(stream, data.previous);
		put(stream, data.state);
		put(stream, data.barrier);
		put(stream, data.danger);
		put(stream, data.value);
		put<unsigned int>(stream, data.is_reached);
		put<unsigned int>(stream, data.blocked_by_enemy);
		put<unsigned int>(stream, data.was_visited);
		put<unsigned int>(stream, data.enemy_near);
		put<unsigned int>(stream, data.enemy_distance);
		put<unsigned int>(stream, data.visible_enemy_can_attack);
		put<unsigned int>(stream, data.is_dangerous);
		put<unsigned int>(stream, data.visible_enemy_near);
		put<unsigned int>(stream, data.visible_enemy_distance);
		put(stream, data.adjusted_move_cost);
		put(stream, data.move_cost);
		put(stream, data.movement_left);
		put<unsigned int>(stream, data.step_count);
		return true;
	}

	VA(0x004fda80, 0x477)
	bool read_path_data(std::streambuf& stream, t_adventure_path_data& data)
	{
		unsigned short version = get<unsigned short>(stream); // nobody looks at the version

		data.direction = get<t_direction>(stream);
		data.enemy_direction = get<t_direction>(stream);
		data.visible_enemy_direction = get<t_direction>(stream);
		data.previous = get<t_adv_map_point>(stream);
		data.state = get<t_army_path_state>(stream);
		data.barrier = get<float>(stream);
		data.danger = get<float>(stream);
		data.value = get<float>(stream);
		data.enemy = NULL;
		data.is_reached = get<unsigned int>(stream);
		data.blocked_by_enemy = get<unsigned int>(stream);
		data.was_visited = get<unsigned int>(stream);
		data.enemy_near = get<unsigned int>(stream);
		data.enemy_distance = get<unsigned int>(stream);
		data.visible_enemy_can_attack = get<unsigned int>(stream);
		data.is_dangerous = get<unsigned int>(stream);
		data.visible_enemy_near = get<unsigned int>(stream);
		data.visible_enemy_distance = get<unsigned int>(stream);
		data.adjusted_move_cost = get<unsigned int>(stream);
		data.move_cost = get<unsigned int>(stream);
		data.movement_left = get<unsigned int>(stream);
		data.step_count = get<unsigned int>(stream);
		return true;
	}
} // namespace

VA(0x004fdf00, 0x7b)
t_army* find_restrictive_enemy(t_adventure_map& map, t_adventure_enemy_marker const& marker, t_adv_map_point point,
                               t_creature_array const& army, t_direction* direction)
{
	t_adventure_path_data const& data = marker.get_existing_data(point);

	if (!data.visible_enemy_can_attack)
		return NULL;
	return find_enemy(map, marker, point, army, direction);
}

VA(0x004fdf80, 0x1e2)
t_army* find_enemy(t_adventure_map& map, t_adventure_enemy_marker const& marker, t_adv_map_point point,
                   t_creature_array const& army, t_direction* direction)
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	t_adventure_path_data const* data = &marker.get_existing_data(point);

	if (!data->enemy_near)
		return NULL;
	while (data->enemy_distance > 0)
	{
		if (direction != NULL)
			*direction = data->enemy_direction;
		if (map.is_ramp_open(point, data->enemy_direction))
			point.on_bridge = !point.on_bridge;
		point += offsets[data->enemy_direction];
		data = &marker.get_existing_data(point);
	}
	if (data->enemy_distance != 0)
		return NULL;

	t_adventure_tile const& tile = map.get_adv_tile(point);

	if (!tile.is_trigger(point.on_bridge))
		return NULL;

	int const* trigger = tile.triggers_begin(point.on_bridge);
	int const* end = tile.triggers_end(point.on_bridge);

	while (trigger != end)
	{
		t_army* enemy = map.get_adv_object(*trigger++).get_army();

		if (enemy != NULL && !enemy->is_graveyard() && enemy->is_triggered_by(army))
			return enemy;
	}
	return NULL;
}

VA(0x004fe170, 0x47)
t_adventure_path_finder::t_adventure_path_finder(t_adventure_map& map)
	: t_adventure_enemy_marker(map), m_can_summon_boat(false), m_area_size(-1), m_area_radius(-1)
{
	m_seeds = NULL;
}

// Whether a hero of the army can call an empty ship of the player.
//
// Retail bug: the answer is meant to be kept, but m_summon_boat_checked never becomes true, so it
// is worked out every time.
VA(0x004fe1c0, 0x80)
bool t_adventure_path_finder::can_summon_boat()
{
	if (m_summon_boat_checked)
		return m_can_summon_boat;
	if (m_path_type != k_path_search_destinations)
		return false;
	m_summon_boat_checked = false;
	m_can_summon_boat = false;

	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*m_army)[i].get_hero();

		if (hero != NULL && hero->can_cast(k_spell_summon_boat))
			break;
	}
	if (i == t_creature_array::k_size)
		return false;
	if (m_map->has_empty_boat(*m_army->get_owner()))
	{
		m_can_summon_boat = true;
		return true;
	}
	return false;
}

VA(0x004fe240, 0x3ff)
void t_adventure_path_finder::initialize()
{
	if (m_initialized)
		return;
	if (m_army == NULL)
		return;
	t_adventure_enemy_marker::initialize();
	m_can_summon_boat = false;
	m_summon_boat_checked = false;

	int radius = m_army->get_patrol_radius();

	if (m_path_type == k_path_search_shown_danger
	    && (m_army->get_patrol_type() == k_patrol_none || radius > k_max_shown_danger_radius))
		radius = k_max_shown_danger_radius;
	m_area_radius = radius + 1;
	m_area_size = m_area_radius * 2 + 1;
	if (m_army->get_army() != NULL)
		m_start = m_army->get_position();
	else if (!m_army->get_virtual_position(m_start))
		return;

	t_adventure_path_point point(m_start);
	int                    movement[2];

	movement[0] = m_army->get_movement(false);
	movement[1] = m_army->get_movement(true);
	m_queue = t_adventure_path_queue();

	bool at_sea = m_army->is_boat() || m_army->is_aquatic();

	point.is_reached = true;
	point.was_visited = true;
	point.enemy_near = false;
	point.visible_enemy_near = false;
	point.previous.row = -1;
	point.previous.column = -1;
	point.previous.level = -1;
	point.move_cost = 0;
	point.state = at_sea ? k_army_path_at_sea : k_army_path_on_land;
	point.movement_left = movement[at_sea];
	point.adjusted_move_cost = 0;
	point.enemy = NULL;
	point.danger = 0;
	point.barrier = 0;
	point.blocked_by_enemy = false;
	point.step_count = 0;

	float value = 0;

	if (m_path_type == k_path_search_destinations)
	{
		point.enemy = find_enemy(*m_map, *this, m_start, *m_army, NULL);
		if (point.enemy != NULL)
		{
			value = m_map->get_ai().get_cache().value_lost_in_combat(*m_army, *point.enemy, false);

			if (value > 0)
				point.danger = value;
		}
	}

	t_adventure_path_data& data = m_path_map.get(point, true);

	copy_enemy_data(data, point);
	m_queue.push(point);
	m_path_map.get(point, true) = point;
}

VA(0x004fe640, 0x348)
bool t_adventure_path_finder::push(t_path_step& step)
{
	t_adventure_path_data& data = m_path_map.get(step.to, true);

	if (data.is_reached)
	{
		if (data.adjusted_move_cost <= step.to.adjusted_move_cost)
			return false;
	}
	else if (m_seeds != NULL)
	{
		switch (m_path_type)
		{
		case k_path_search_guarding:
			if (check_trigger(step) != NULL)
				m_seeds->push_back(step.to);
			break;
		case k_path_search_shown_danger:
			if (!data.was_visited)
				m_seeds->push_back(step.to);
			break;
		case k_path_search_unknown_14:
			if (!data.was_visited)
			{
				// outside of the 5 x 5 cells around the start
				int column = step.to.column - m_start.column + 2;
				int row = step.to.row - m_start.row + 2;

				if (column < 0 || column >= 5 || row < 0 || row >= 5)
					m_seeds->push_back(step.to);
			}
			break;
		case k_path_search_guard_danger:
		case k_path_search_danger:
			if (!data.was_visited && !data.enemy_near)
				m_seeds->push_back(step.to);
			break;
		default:
			m_seeds->push_back(step.to);
			break;
		}
	}
	copy_enemy_data(data, step.to);
	if (step.to.enemy_near && !step.to.blocked_by_enemy)
	{
		step.to.blocked_by_enemy = true;
		if (m_path_type == k_path_search_caravan)
			step.to.adjusted_move_cost += k_enemy_penalty;
	}
	// Evidence: the debug build has two assertions here. The second one asks a condition of
	// nine bytes, calls something with step.from and compares a member of the answer with one
	// of the step. The words are ours, after that shape. The costs of a caravan can overflow by
	// the penalty above.
	assert(step.to.previous == step.from);
	assert(m_path_type == k_path_search_caravan
	       || step.to.adjusted_move_cost >= m_path_map.get(step.from, true).adjusted_move_cost);
	data = step.to;
	if (!step.to.is_reached)
		return false;
	else
	{
		m_queue.push(step.to);
		return true;
	}
}

// Whether the step may go to a cell that is blocked: onto an object that it sets off, and in a
// search for dangers, which marks the cell but does not go on from it.
VA(0x004fe990, 0xea)
bool t_adventure_path_finder::enter_blocked_tile(t_path_step& step)
{
	if (check_trigger(step) != NULL)
	{
		if (!step.tile->blocks_army(*m_army, *m_map, step.to.on_bridge, m_path_type)
		    && m_map->corners_block(step.from, step.to, step.direction))
			return false;
		return true;
	}
	if (m_path_type != k_path_search_danger && m_path_type != k_path_search_guard_danger
	    && m_path_type != k_path_search_shown_danger)
		return false;
	if (step.tile->blocks_army(*m_army, *m_map, step.to.on_bridge, m_path_type))
		return false;
	step.to.is_reached = false;
	return true;
}

t_adventure_object* t_adventure_path_finder::check_trigger(t_path_step& step) const
{
	if (!step.trigger_is_known)
	{
		step.trigger_is_known = true;
		step.trigger = m_map->get_trigger_object(step.from, step.direction, m_army);
	}
	return step.trigger;
}

// Dead in retail (never called): every step on water is allowed.
//
// Evidence: size in the debug build, which has it here.
// Chosen for the match, not proven: true; false is as long.
bool t_adventure_path_finder::validate_water_step(t_path_step const& step) const
{
	return true;
}

// Whether the step may lead over water or ashore. It gets the state behind it, and what a ship
// costs that has to be called or built first.
VA(0x004fea80, 0x474)
bool t_adventure_path_finder::check_water(t_path_step& step)
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	if (step.from.state == k_army_path_at_sea)
	{
		if (m_map->is_land(step.to))
		{
			if (m_path_type == k_path_search_value)
				return false;

			t_adventure_object* trigger = check_trigger(step);

			if (trigger != NULL)
			{
				if (!trigger->is_actor())
					return false;
			}
			else if (m_path_type == k_path_search_wandering || m_path_type == k_path_search_guarding)
				return false;
			if (m_path_type == k_path_search_nearby_space)
				return false;
			if (m_path_type != k_path_search_visible && m_path_type != k_path_search_enemy_attack
			    && m_path_type != k_path_search_danger && m_path_type != k_path_search_guard_danger
			    && m_path_type != k_path_search_shown_danger && m_path_type != k_path_search_wandering
			    && m_path_type != k_path_search_guarding)
				step.to.state = k_army_path_on_land;
			return true;
		}
		// A ship does not cut a corner of the land. From S it gets to x only by the third cell:
		//
		//     # x
		//     S ~
		if (step.direction & 1)
		{
			t_adv_map_point point;

			point = step.from + offsets[clockwise(step.direction, 1)];
			if (!m_map->is_valid(point))
				return false;
			if (m_map->is_land(point))
				return false;
			point = step.from + offsets[counter_clockwise(step.direction, 1)];
			if (!m_map->is_valid(point))
				return false;
			if (m_map->is_land(point))
				return false;
		}
		return true;
	}
	if (step.to.on_bridge || m_map->is_land(step.to))
		return true;
	if (m_path_type == k_path_search_danger || m_path_type == k_path_search_guard_danger
	    || m_path_type == k_path_search_shown_danger)
		return true;
	if (m_path_type == k_path_search_nearby_space || m_path_type == k_path_search_caravan)
		return false;

	t_adventure_object* trigger = check_trigger(step);

	if (trigger != NULL)
	{
		if (trigger->is_boat())
		{
			if (m_path_type != k_path_search_visible && m_path_type != k_path_search_enemy_attack
			    && m_path_type != k_path_search_wandering && m_path_type != k_path_search_guarding)
				step.to.state = k_army_path_at_sea;
			return true;
		}
	}
	else if (m_path_type == k_path_search_wandering || m_path_type == k_path_search_guarding)
		return false;
	if (m_path_type != k_path_search_destinations)
		return false;
	if (can_summon_boat())
		step.to.barrier = 1000.0f;
	else
	{
		if (!step.tile->ai_can_build_ship())
			return false;

		t_adventure_ai const& ai = m_map->get_ai();

		step.to.barrier = ai.get_ship_construction_barrier();
	}
	step.to.state = k_army_path_at_sea;
	return true;
}

// Whether a computer player dares the step. It gets the part of the army's value that it may cost:
// a fight with an enemy that reaches the cell, what the object there takes, and the danger of a
// cell where the army ends its day.
VA(0x004fef00, 0x280)
bool t_adventure_path_finder::check_danger(t_path_step& step) const
{
	t_creature_array* enemy = find_enemy(*m_map, *this, step.to, *m_army, NULL);

	step.to.danger = 0;
	if (enemy != NULL && enemy != step.from.enemy)
	{
		t_adventure_ai& ai = m_map->get_ai();
		float           value = ai.get_cache().value_lost_in_combat(*m_army, *enemy, false);

		if (value > 0)
			step.to.danger += value;
	}
	step.to.enemy = enemy;

	float danger = (*m_danger_map)[get_map_index(*m_map, step.to)];

	step.to.is_dangerous = danger > 0;
	// Dead in retail (redundant): both branches below set it again.
	if (step.from.is_dangerous == false && step.to.is_dangerous == true)
		step.to.movement_left = m_max_movement[step.to.state == k_army_path_at_sea];
	if (check_trigger(step) != NULL)
		step.to.danger += step.trigger->ai_activation_value_drop(*m_army);
	if (step.to.move_cost >= step.from.movement_left)
	{
		if (step.to.is_dangerous && (step.trigger == NULL || step.from.state != step.to.state))
			step.to.danger += danger;
		step.to.movement_left = m_max_movement[step.to.state == k_army_path_at_sea];
	}
	else
	{
		step.to.movement_left = step.from.movement_left - step.to.move_cost;
		// An army that can hardly go on is taken to stop there.
		if (step.from.movement_left <= 400 && step.to.is_dangerous)
		{
			step.to.danger += danger;
			step.to.movement_left = m_max_movement[step.to.state == k_army_path_at_sea];
		}
	}
	step.to.adjusted_move_cost += k_barrier_weight * step.to.barrier;
	step.to.adjusted_move_cost += k_danger_weight * step.to.danger;
	step.to.barrier += step.from.barrier;
	step.to.danger += step.from.danger;
	if (step.to.danger >= 1.0f)
	{
		t_adventure_ai const& ai = m_map->get_ai();

		if (!ai.impending_defeat() && !ai.ignore_pathing_danger())
			return false;
	}
	return true;
}

VA(0x004ff180, 0xd9c)
void t_adventure_path_finder::search_to(t_adv_map_point const* destination, unsigned int limit,
                                        t_handler_2<t_adventure_path_point const&, bool&> handler)
{
	// Evidence: the names simple_search, computer_search, is_owned_by_computer and too_far are
	// ours. They put these locals where the debug build has them: simple_search and
	// destination_data within 0x80 bytes of the frame pointer, the other three beyond. Other
	// names would do that too.
	bool simple_search = m_path_type == k_path_search_visible || m_path_type == k_path_search_enemy_attack;
	bool computer_search = m_path_type == k_path_search_destinations; // Dead in retail (never read); which type is ours.
	bool at_sea = m_army->is_boat() || m_army->is_aquatic();
#line 688
	static t_profile_marker marker("search to", format_string("%s(%d)", __FILE__, __LINE__));
	t_profile_timer         timer(marker, true);

	initialize();

	t_adventure_path_data const* destination_data = NULL;

	if (destination != NULL)
	{
		destination_data = &m_path_map.get(*destination, true);
		assert(destination_data != NULL);
		if (destination_data->is_reached)
			return;
		if ((*m_map)[*destination].is_blocked(destination->on_bridge)
		    && m_map->get_trigger_object(*destination, m_army) == NULL)
			return;
	}

	t_adv_map_point            points[k_direction_count];
	bool                       blocked[k_direction_count];
	bool                       valid[k_direction_count];
	t_player const*            owner = m_army->get_owner();
	bool                       is_owned_by_computer = owner != NULL ? owner->is_computer() : false; // Dead in retail (never read)
	std::list<t_adv_map_point> too_far;
	t_adventure_ai const&      ai = m_map->get_ai(); // Dead in retail (never read)
	t_path_step                step;
	int                        terrain_costs[k_terrain_count];

	m_max_movement[0] = m_army->get_max_movement(false);
	m_max_movement[1] = m_army->get_max_movement(true);
	for (t_terrain_type terrain = t_terrain_type(0); terrain < k_terrain_count; enum_incr(terrain))
		terrain_costs[terrain] = m_army->get_move_cost(terrain);
	while (!m_queue.empty())
	{
		if (destination_data != NULL && destination_data->is_reached)
			return;
		step.from = m_queue.top();
		m_queue.pop();

		t_adventure_path_data const& data = m_path_map.get(step.from, true);

		// a shorter way to the cell was found since
		if (step.from.adjusted_move_cost > data.adjusted_move_cost)
			continue;
		// Evidence: the debug build has two assertions here, and their words are ours. Its tests
		// are 3 and 9 bytes shorter than these, 12 and 8 bytes.
		assert(data.is_reached);
		assert(step.from.adjusted_move_cost == data.adjusted_move_cost);
		step.from = t_adventure_path_point(step.from, data);
		if (!simple_search && m_path_type != k_path_search_wandering && m_path_type != k_path_search_guarding)
			at_sea = step.from.state == k_army_path_at_sea;
		if (at_sea == (step.from.on_bridge || m_map->is_land(step.from)))
			continue;

		t_adventure_tile const& tile = (*m_map)[step.from];

		if (tile.blocks_army(*m_army, *m_map, step.from.on_bridge, m_path_type))
			continue;
		if (limit < step.from.move_cost)
		{
			too_far.push_back(step.from);
			continue;
		}

		bool is_done = false;

		handler(step.from, is_done);
		if (is_done)
			return;
		find_blocked_directions(step.from, *m_army, at_sea, points, blocked, valid);
		for (step.direction = k_direction_northeast; step.direction < k_direction_count; enum_incr(step.direction))
		{
			if (!valid[step.direction])
				continue;
			if ((m_path_type == k_path_search_visible || (m_path_type == k_path_search_value && step.from.step_count > 1))
			    && step.from.visible_enemy_can_attack && step.from.visible_enemy_direction != step.direction)
				continue;
			step.to = t_adventure_path_point(points[step.direction]);
			if (!simple_search && m_start == step.to)
				continue;
			step.trigger_is_known = false;
			step.trigger = NULL;
			step.tile = &(*m_map)[step.to];
			if (blocked[step.direction] && !enter_blocked_tile(step))
				continue;
			step.to.enemy = NULL;
			step.to.is_dangerous = false;
			step.to.barrier = 0;
			step.to.adjusted_move_cost = 0;
			step.to.state = step.from.state;
			if (!check_water(step))
				continue;
			if (step.to.on_bridge)
				step.to.move_cost = k_good_road_cost;
			else if (at_sea)
				step.to.move_cost = k_basic_terrain_cost;
			else
			{
				step.to.move_cost = terrain_costs[step.tile->get_terrain()];
				// a road counts only from cell to cell
				if (tile.get_road_type() != k_road_none && step.tile->get_road_type() != k_road_none)
				{
					if (step.tile->get_road_type() == k_road_dirt)
						step.to.move_cost = k_basic_terrain_cost;
					else
						step.to.move_cost = k_good_road_cost;
				}
			}
			if (step.direction & 1) // over a corner of the cell
				step.to.move_cost += step.to.move_cost / 2;
			// going on board and ashore takes the rest of the day
			if (step.to.state != step.from.state)
				step.to.move_cost = step.from.movement_left;
			if (m_path_type == k_path_search_destinations)
			{
				if (!check_danger(step))
					continue;
			}
			else if (step.to.move_cost >= step.from.movement_left)
				step.to.movement_left = m_max_movement[step.to.state == k_army_path_at_sea];
			else
				step.to.movement_left = step.from.movement_left - step.to.move_cost;
			step.to.adjusted_move_cost += step.to.move_cost;
			step.to.adjusted_move_cost += step.from.adjusted_move_cost;
			step.to.is_reached = true;
			step.to.was_visited = true;
			step.to.move_cost += step.from.move_cost;
			step.to.previous = step.from;
			step.to.direction = step.direction;
			step.to.blocked_by_enemy = step.from.blocked_by_enemy;
			step.to.step_count = step.from.step_count + 1;
			assert(step.to.adjusted_move_cost >= step.from.adjusted_move_cost);
			if (simple_search)
				push(step);
			else if (validate_point(step.to) && push(step))
			{
				t_adventure_object* trigger = check_trigger(step);

				if (trigger != NULL && m_path_type != k_path_search_wandering && m_path_type != k_path_search_guarding)
					trigger->pathing_destination_query(step.to, *this);
			}
		}
	}
	// The next search can go on from here.
	while (!too_far.empty())
	{
		t_adv_map_point              point = too_far.back();
		t_adventure_path_data const& data = m_path_map.get(point, true);
		t_adventure_path_point       path_point(point, data);

		m_queue.push(path_point);
		too_far.pop_back();
	}
}

// Despite its name: whether the point lies in the area that the army of a computer player patrols,
// or in the one of a danger search.
VA(0x004fff30, 0xfe)
bool t_adventure_path_finder::validate_danger(t_adventure_path_point const& point)
{
	if (m_army->get_owner() != NULL && !m_army->get_owner()->is_computer())
		return true;

	t_patrol_type patrol_type = m_army->get_patrol_type();

	if (patrol_type == k_patrol_none && m_path_type != k_path_search_shown_danger)
		return true;
	if (patrol_type == k_patrol_guard)
	{
		if (point.level != m_start.level || point.step_count > m_area_radius)
			return false;
		return true;
	}

	int column = point.column - m_start.column + m_area_radius;
	int row = point.row - m_start.row + m_area_radius;

	if (column < 0 || column >= m_area_size || row < 0 || row >= m_area_size)
		return false;
	// The area for a patrol radius of 2, with an m_area_radius of 3 and an m_area_size of 7:
	//
	//     e e e e e e e
	//     e . . . . . e      S  the start, row and column 3 here
	//     e . . . . . e      .  the cells inside
	//     e . . S . . e      e  the edge
	//     e . . . . . e
	//     e . . . . . e
	//     e e e e e e e
	//
	// The way may come to the edge of the area, but not go along it.
	if (column == 0 || row == 0 || column == m_area_size - 1 || row == m_area_size - 1)
	{
		column = point.previous.column - m_start.column + m_area_radius;
		row = point.previous.row - m_start.row + m_area_radius;
		if (column == 0 || row == 0 || column == m_area_size - 1 || row == m_area_size - 1)
			return false;
	}
	return true;
}

VA(0x00500030, 0xd0)
bool t_adventure_path_finder::validate_point(t_adventure_path_point const& point)
{
	switch (m_path_type)
	{
	case k_path_search_guarding:
		if (point.level != m_start.level || point.step_count > m_area_radius)
			return false;
		return true;
	case k_path_search_shown_danger:
	case k_path_search_guard_danger:
	case k_path_search_danger:
	case k_path_search_unknown_14:
		return validate_danger(point);
	case k_path_search_value:
		if (point.level != m_start.level || point.step_count > 2)
			return false;
		return true;
	case k_path_search_destinations:
	case k_path_search_unknown_10:
	case k_path_search_wandering:
		if (m_army->get_patrol_type() != k_patrol_none)
		{
			int column = point.column - m_start.column + m_area_radius;
			int row = point.row - m_start.row + m_area_radius;

			if (column < 0 || column >= m_area_size || row < 0 || row >= m_area_size)
				return false;
		}
		return true;
	}
	return true;
}

VA(0x00500100, 0x53)
t_adventure_path_data const& t_adventure_path_finder::get_data(t_adv_map_point const& point)
{
	search_to(&point, std::numeric_limits<unsigned int>::max());
	return m_path_map.get(point, true);
}

VA(0x00500160, 0x238)
bool t_adventure_path_finder::get_path(t_adv_map_point point, t_adventure_path& path, unsigned int limit)
{
	search_to(&point, limit, NULL);
	path.clear();
	if (!m_path_map.point_exists(point))
		return false;

	t_adventure_path_data data = m_path_map.get(point, true);

	if (!data.is_reached)
		return false;
	while (data.previous.column >= 0)
	{
		path.push_back(t_adventure_path_point(point, data));
		assert(data.previous != point);
		if (data.previous == point)
			return false;
		point = data.previous;

		t_adventure_path_data const& next = m_path_map.get(point, true);

		// Evidence: the debug build compares a member of both here; which one and
		// how is our reading.
		assert(next.adjusted_move_cost <= data.adjusted_move_cost);
		data = next;
	}
	return path.size() > 0;
}

VA(0x005003a0, 0x30)
void t_adventure_path_finder::seed_position(std::list<t_adv_map_point>& points, unsigned int limit)
{
	assert(m_seeds == NULL);
	m_seeds = &points;
	search_to(NULL, limit);
	m_seeds = NULL;
}

VA(0x005003d0, 0x75)
void t_adventure_path_finder::handler_based_search(t_handler_2<t_adventure_path_point const&, bool&> handler)
{
	search_to(NULL, std::numeric_limits<unsigned int>::max(), handler);
}

// Retail bug: an enemy at the place adds to the danger, but unlike check_danger() this does not
// make the way longer and does not forbid it, and the danger of the cell itself is not asked.
VA(0x00500450, 0x399)
bool t_adventure_path_finder::push(t_adv_map_point const& place, t_adventure_path_point const& point, unsigned int move_cost,
                                   unsigned int penalty, float barrier, t_army_path_state state)
{
	initialize();

	t_path_step step;

	step.to = t_adventure_path_point(place, point);
	step.from = point;
	if (state == k_army_path_keep_state)
		state = point.state;
	else if (state == k_army_path_by_terrain)
		state = m_map->is_ocean(place) ? k_army_path_at_sea : k_army_path_on_land;

	unsigned int adjusted_move_cost = point.adjusted_move_cost + move_cost + penalty;

	step.to.move_cost = point.move_cost + move_cost;
	step.to.barrier = point.barrier + barrier;
	step.to.adjusted_move_cost = adjusted_move_cost + k_barrier_weight * barrier;
	step.to.is_reached = true;
	step.to.was_visited = true;
	step.to.previous = point;
	step.to.direction = get_direction(get_angle(place - point));
	step.to.state = state;
	step.to.step_count = point.step_count + 1;
	step.direction = step.to.direction;
	step.trigger_is_known = true;
	step.trigger = NULL;
	if (move_cost >= point.movement_left)
		step.to.movement_left = m_army->get_max_movement(state == k_army_path_at_sea);
	else
		step.to.movement_left = point.movement_left - move_cost;
	if (m_path_type == k_path_search_destinations)
	{
		t_creature_array* enemy = find_enemy(*m_map, *this, step.to, *m_army, NULL);

		if (enemy != point.enemy && enemy != NULL)
		{
			float value = m_map->get_ai().get_cache().value_lost_in_combat(*m_army, *enemy, false);

			if (value > 0)
				step.to.danger += value;
		}
		step.to.enemy = enemy;
	}
	if (validate_point(step.to))
		return push(step);
	return false;
}

VA(0x005007f0, 0xcf)
bool t_adventure_path_point::read(std::streambuf& stream)
{
	unsigned short   version = get<unsigned short>(stream); // Dead in retail (never used)
	t_adv_map_point* point = this;

	assert(point != NULL);
	*point = get<t_adv_map_point>(stream);
	return read_path_data(stream, *this);
}

VA(0x005008c0, 0x95)
bool t_adventure_path_point::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_path_point_version);
	put<t_adv_map_point>(stream, *this);
	return write_path_data(stream, *this);
}

VA(0x00500960, 0x5f)
bool t_adventure_path::read(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_path_version)
		return false;
	return read(stream, version);
}

namespace
{
	// How the oldest saved games have a path.
	//
	// The first word is that of t_adventure_path_data but for bit 19, which is
	// visible_enemy_can_attack here. There is no enemy_can_attack, and no step_count.
	struct t_adventure_path_data_old
	{
		unsigned          is_reached : 1;
		t_direction       direction : 5;
		unsigned          blocked_by_enemy : 1;
		unsigned          was_visited : 1;
		unsigned          enemy_near : 1;
		t_direction       enemy_direction : 5;
		unsigned          enemy_distance : 5;
		unsigned          visible_enemy_can_attack : 1;
		unsigned          is_dangerous : 1;
		unsigned          visible_enemy_near : 1;
		t_direction       visible_enemy_direction : 5;
		unsigned          visible_enemy_distance : 5;
		unsigned int      adjusted_move_cost;
		float             barrier;
		t_creature_array* enemy;
		float             danger;
		t_adv_map_point   previous;
		unsigned int      move_cost;
		unsigned int      movement_left;
		t_army_path_state state;
		float             value;
	};

	struct t_adventure_path_point_old : public t_adventure_path_data_old, public t_adv_map_point
	{
	};
} // namespace

VA(0x005009c0, 0x3c4)
bool t_adventure_path::read(std::streambuf& stream, int version)
{
	int count = get<int>(stream);

	if (version == k_unversioned_path)
	{
		clear();
		for (int i = 0; i < count; i++)
		{
			t_adventure_path_point_old old_point = get<t_adventure_path_point_old>(stream);
			t_adventure_path_point     point;

			t_adv_map_point* place = &point;

			assert(place != NULL);
			*place = old_point;
			point.is_reached = old_point.is_reached;
			point.direction = old_point.direction;
			point.blocked_by_enemy = old_point.blocked_by_enemy;
			point.was_visited = old_point.was_visited;
			point.enemy_near = old_point.enemy_near;
			point.enemy_direction = old_point.enemy_direction;
			point.enemy_distance = old_point.enemy_distance;
			point.visible_enemy_can_attack = old_point.visible_enemy_can_attack;
			point.is_dangerous = old_point.is_dangerous;
			point.visible_enemy_near = old_point.visible_enemy_near;
			point.visible_enemy_direction = old_point.visible_enemy_direction;
			point.visible_enemy_distance = old_point.visible_enemy_distance;
			point.adjusted_move_cost = old_point.adjusted_move_cost;
			point.barrier = old_point.barrier;
			point.enemy = old_point.enemy;
			point.danger = old_point.danger;
			point.previous = old_point.previous;
			point.move_cost = old_point.move_cost;
			point.movement_left = old_point.movement_left;
			point.state = old_point.state;
			point.value = old_point.value;
			point.step_count = 0;
			push_back(point);
		}
	}
	else
	{
		resize(count);
		for (int i = 0; i < count; i++)
		{
			if (!(*this)[i].read(stream))
				return false;
		}
	}
	return true;
}

VA(0x00500d90, 0xbc)
bool t_adventure_path::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_path_version);

	int count = size();

	put(stream, count);

	const_iterator iter = begin();
	const_iterator last = end();

	while (iter != last)
	{
		if (!(iter++)->write(stream))
			return false;
	}
	return true;
}

namespace
{
	// Lets a search begin at the cells around an object.
	class t_adjacent_point_pusher
	{
	public:
		t_adjacent_point_pusher();

		bool push(t_adventure_path_finder& finder, t_adventure_object const& object, t_creature_array& army,
		          t_handler_1<t_adv_map_point const&> place_army);

	private:
		void scanner(t_adv_map_point const& adjacent_point, t_adv_map_point const& point, bool& stop);

		t_creature_array*                   m_army;
		bool                                m_found;
		t_adventure_map*                    m_map;
		t_adventure_path_finder*            m_finder;
		t_handler_1<t_adv_map_point const&> m_place_army;
		t_adventure_path_point              m_point; // where the army stands
	};

	t_adjacent_point_pusher::t_adjacent_point_pusher() : m_finder(NULL)
	{
	}

	VA(0x00500e50, 0x103)
	bool t_adjacent_point_pusher::push(t_adventure_path_finder& finder, t_adventure_object const& object, t_creature_array& army,
	                                   t_handler_1<t_adv_map_point const&> place_army)
	{
		m_finder = &finder;
		m_army = &army;
		m_place_army = place_army;
		m_found = false;
		m_map = finder.get_map();

		t_handler_3<t_adv_map_point const&, t_adv_map_point const&, bool&> handler =
			bound_handler(*this, &t_adjacent_point_pusher::scanner);
		t_adv_map_point                                                    point;

		object.scan_adjacent_spaces(handler, point);
		return m_found;
	}

	VA(0x00500f60, 0x16d)
	void t_adjacent_point_pusher::scanner(t_adv_map_point const& adjacent_point, t_adv_map_point const& point, bool& stop)
	{
		stop = false;
		if (!m_map->is_valid(point))
			return;
		if (!m_found)
		{
			m_place_army(point);
			m_finder->set_army(m_army);
			m_point = t_adventure_path_point(point, m_finder->get_data(point));
			m_found = true;
		}

		bool is_land = m_map->is_land(point);

		if (m_map->is_valid(adjacent_point) && m_map->is_land(adjacent_point) == is_land)
			m_finder->push(adjacent_point, m_point, 0, 0, 0, k_army_path_by_terrain);
	}
} // namespace

VA(0x005010d0, 0xfe)
bool start_object_adjacent_pathfind(t_adventure_path_finder& finder, t_adventure_object const& object, t_creature_array& army,
                                    t_path_search_type search_type, t_handler_1<t_adv_map_point const&> place_army)
{
	finder.clear();
	finder.set_path_type(search_type);

	t_adjacent_point_pusher pusher;

	return pusher.push(finder, object, army, place_army);
}
