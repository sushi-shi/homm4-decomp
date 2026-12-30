#include "precompiled.h"

#include "adventure_enemy_marker.h"

#include <algorithm>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "adventure_map.h"
#include "army.h"
#include "enum_operators.h"
#include "options.h"
#include "path_search_type.h"
#include "player.h"
#include "profile.h"

namespace
{
	class t_actual_enemy_data_view : public t_adventure_path_finder_enemy_data_view
	{
	public:
		virtual bool compare_point(t_adventure_path_data const& data, t_adventure_path_data const& point) const;
		virtual void set_point(t_adventure_path_data& data, t_adventure_path_data const& point) const;
	};

	class t_visible_enemy_data_view : public t_adventure_path_finder_enemy_data_view
	{
	public:
		virtual bool compare_point(t_adventure_path_data const& data, t_adventure_path_data const& point) const;
		virtual void set_point(t_adventure_path_data& data, t_adventure_path_data const& point) const;
	};

	// The point with the lowest cost stands at the end.
	class t_compare_move_cost
	{
	public:
		bool operator()(t_adventure_path_point const& left, t_adventure_path_point const& right) const
		{
			return left.move_cost > right.move_cost;
		}
	};

	VA(0x004972e0, 0x4c)
	bool t_actual_enemy_data_view::compare_point(t_adventure_path_data const& data, t_adventure_path_data const& point) const
	{
		if (!data.enemy_near)
			return false;
		if (data.enemy_can_attack && !point.visible_enemy_can_attack)
			return true;
		if (!data.enemy_can_attack && point.visible_enemy_can_attack)
			return false;
		return point.move_cost >= data.enemy_distance;
	}

	VA(0x00497330, 0x49)
	void t_actual_enemy_data_view::set_point(t_adventure_path_data& data, t_adventure_path_data const& point) const
	{
		data.enemy_can_attack = point.visible_enemy_can_attack;
		data.enemy_near = true;
		data.enemy_direction = point.direction;
		data.enemy_distance = point.move_cost;
	}

	VA(0x00497380, 0x4c)
	bool t_visible_enemy_data_view::compare_point(t_adventure_path_data const& data, t_adventure_path_data const& point) const
	{
		if (!data.visible_enemy_near)
			return false;
		if (data.visible_enemy_can_attack && !point.visible_enemy_can_attack)
			return true;
		if (!data.visible_enemy_can_attack && point.visible_enemy_can_attack)
			return false;
		return point.move_cost >= data.visible_enemy_distance;
	}

	VA(0x004973d0, 0x4a)
	void t_visible_enemy_data_view::set_point(t_adventure_path_data& data, t_adventure_path_data const& point) const
	{
		data.visible_enemy_can_attack = point.visible_enemy_can_attack;
		data.visible_enemy_near = true;
		data.visible_enemy_direction = point.direction;
		data.visible_enemy_distance = point.move_cost;
	}

	// The owner of the army has not seen the tile.
	bool blocked_by_shroud(t_creature_array const& army, t_adventure_tile const& tile, t_path_search_type type)
	{
		if ((type != k_path_search_visible && type != k_path_search_caravan) || !get_enable_shroud())
			return false;

		t_player* owner = army.get_owner();

		return owner != NULL && tile.get_visibility(owner->get_team()) == k_tile_unexplored;
	}
}

t_adv_path_sector::t_adv_path_sector()
{
	memset(m_data, 0, sizeof(m_data));
	m_enemies_marked = false;
}

t_adv_path_map::t_adv_path_map(int size, int level_count)
{
	m_size = (size + t_adv_path_sector::k_size - 1) >> t_adv_path_sector::k_size_shift;
	m_levels = level_count;

	int count = m_size * m_size * m_levels * 2;

	assert(count > 0); // the debug build has an assertion here; its condition is ours
	m_data.resize(count);
}

VA(0x00497420, 0x12a)
void t_adv_path_map::clear()
{
	m_data.clear();

	int count = m_size * m_size * m_levels * 2;

	assert(count > 0);
	m_data.resize(count);
}

static int const k_sector_margin = 2; // the enemies are marked so many cells beyond the sector on each side

// The sector of a point. With mark_enemies the enemies that can reach it are marked first.
//
// The sectors stand in m_data level by level, first those of the ground and then those of the
// bridges, and in a level row by row. For two levels of 3 by 3 sectors:
//
//      ground: level 0   level 1       bridges: level 0   level 1
//          0  1  2       9 10 11           18 19 20       27 28 29
//          3  4  5      12 13 14           21 22 23       30 31 32
//          6  7  8      15 16 17           24 25 26       33 34 35
//
// An enemy marks the cells up to two away from it. So those that stand so far outside of the sector
// are marked, too. The rows and columns are counted from the first cell of the sector:
//
//          -2  0            15 17
//       -2  +------------------+
//        0  |  +------------+  |
//           |  | the sector |  |
//       15  |  +------------+  |
//       17  +------------------+
VA(0x00497550, 0x180)
t_adv_path_sector* t_adv_path_map::get_sector(t_adv_map_point const& point, bool mark_enemies) const
{
	int                               index = calculate_data_index(point);
	t_counted_ptr<t_adv_path_sector>& sector = m_data[index];

	if (sector.get() == NULL)
		sector = new t_adv_path_sector;
	if (mark_enemies && !sector->enemies_are_marked())
	{
		t_adv_map_point start = point;

		start.row &= ~(t_adv_path_sector::k_size - 1);
		start.column &= ~(t_adv_path_sector::k_size - 1);
		start.row -= k_sector_margin;
		start.column -= k_sector_margin;
		sector->set_enemies_marked(true);

		// The enemies on a bridge and those below it are marked together.
		t_adv_map_point other = point;

		other.on_bridge = !point.on_bridge;

		index = calculate_data_index(other);

		t_adv_path_sector* other_sector = m_data[index];

		if (other_sector == NULL || !other_sector->enemies_are_marked())
			m_parent->mark_enemies(start, t_adv_path_sector::k_size + 2 * k_sector_margin, t_adv_path_sector::k_size + 2 * k_sector_margin);
	}
	return sector;
}

VA(0x004976d0, 0x114)
t_adventure_enemy_marker::t_adventure_enemy_marker(t_adventure_map& map)
	: m_path_map(map.get_size(), map.get_num_levels())
{
	m_map = &map;
	m_initialized = false;
	m_path_type = k_path_search_visible;
	m_path_map.set_parent(this);
}

VA(0x004977f0, 0x19)
void t_adventure_enemy_marker::initialize()
{
	if (m_initialized)
		return;
	if (m_army == NULL)
		return;
	m_initialized = true;
	m_path_map.clear();
}

VA(0x00497810, 0x1d5)
void t_adventure_enemy_marker::find_blocked_directions(t_adventure_path_point const& point, t_creature_array const& army,
                                                       bool at_sea, t_adv_map_point* points, bool* blocked, bool* valid)
{
	static t_map_point_2d const* offsets = get_direction_offsets();

	for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
	{
		t_adv_map_point new_point = point + offsets[direction];

		valid[direction] = m_map->is_valid(new_point);
		blocked[direction] = !valid[direction];
		if (!valid[direction])
			continue;

		t_adventure_tile const& tile = m_map->get_adv_tile(new_point);

		if (m_map->is_ramp_open(point, direction))
			new_point.on_bridge = !new_point.on_bridge;
		points[direction] = new_point;
		if (at_sea && tile.has_ramp())
		{
			blocked[direction] = true;
			continue;
		}
		if (tile.blocks_army(army, *m_map, new_point.on_bridge, m_path_type) || blocked_by_shroud(army, tile, m_path_type)
		    || m_map->is_blocked(point, direction))
			blocked[direction] = true;
	}
}

// Marks the cells that an enemy reaches with one or two steps.
//
// A step over an edge costs 2 and one over a corner 3, and the search does not turn back. So each
// cell gets the length of the shortest way from the enemy, where nothing is in the way:
//
//      6  5  4  5  6
//      5  3  2  3  5
//      4  2  0  2  4      0 is the cell of the enemy
//      5  3  2  3  5
//      6  5  4  5  6
//
// Evidence: !is_ocean() in the first of the two tests at the end copies one function more, which
// both compilers need. is_ocean() in the second test, or in both, gives another code.
VA(0x004979f0, 0xa61)
void t_adventure_enemy_marker::mark_enemy(t_army const* enemy, t_adventure_path_finder_enemy_data_view const& view,
                                          t_skill_mastery stealth)
{
	t_adventure_path_point point = enemy->get_position();
	t_adv_map_point        start;

	start = point;

	// Retail bug: the direction of this first point is never set, and set_point copies it for the
	// cell of the enemy itself. t_army_mover::initialize asks get_direction_offset for it when an
	// army attacks, so that reads outside of its table for most values. The cell that comes out is
	// only compared with the next one of the way, and an attack ends there.
	//
	// Evidence: a debug build fills the variables of a function with 0xcc, which makes 6 of these
	// five bits, a valid direction. So the assertion there never told the authors.
	point.move_cost = 0;
	point.is_reached = true;
	point.visible_enemy_can_attack = true;
	view.set_point(m_path_map.get(point, false), point);
	if (enemy->get_anti_stealth_level() + 1 < stealth)
		return;

	enum
	{
		k_distance = 2,
		k_size = 2 * k_distance + 1
	};

	t_adv_map_point                     points[k_direction_count];
	t_adv_map_point                     new_position; // Dead in retail (never used): the debug build has it
	bool                                blocked[k_direction_count];
	bool                                valid[k_direction_count];
	t_adventure_path_data               local_map[k_size][k_size];
	std::vector<t_adventure_path_point> stack;
	bool                                at_sea = !m_map->is_land(point) && !point.on_bridge;
	t_direction                         direction;
	int                                 distance;
	int                                 data_column;
	int                                 data_row;
	int                                 new_distance;
	bool                                enemy_can_attack;

	// Evidence: in the debug build these six and new_position, at_sea and stack lie nearest
	// in the frame, in front of the big locals, so they are of the whole function. The
	// names start, local_map and enemy_can_attack are chosen: they give each local the
	// distance of the debug build.
	memset(local_map, 0, sizeof(local_map));
	local_map[k_distance][k_distance] = point;
	stack.push_back(point);
	while (!stack.empty())
	{
		point = stack.back();
		stack.pop_back();
		find_blocked_directions(point, *enemy, at_sea, points, blocked, valid);

		distance = abs(point.column - start.column) + abs(point.row - start.row);

		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			if (!valid[direction])
				continue;

			t_adventure_path_point new_point = points[direction];

			enemy_can_attack = true;
			if (blocked[direction])
			{
				if (m_map->corners_block(point, new_point, direction))
					enemy_can_attack = false;
				if (m_map->get_trigger_object(point, direction, enemy) == NULL && !(direction & 1))
					continue;
			}

			data_column = new_point.column - start.column + k_distance;
			data_row = new_point.row - start.row + k_distance;

			if (data_column < 0 || data_column >= k_size || data_row < 0 || data_row >= k_size)
				continue;

			int column = abs(new_point.column - start.column);
			int row = abs(new_point.row - start.row);

			new_distance = column + row;

			if (new_distance < distance)
				continue;

			t_direction new_direction = opposite(direction);
			int         move_cost = 2;
			int         is_diagonal = direction & 1;

			if (is_diagonal)
				move_cost = 3;
			new_point.move_cost = point.move_cost + move_cost;

			t_adv_map_point next_position; // Dead in retail (never used): the debug build has it

			new_point.is_reached = true;
			new_point.visible_enemy_can_attack = enemy_can_attack;
			new_point.previous = point;
			new_point.direction = new_direction;

			t_adventure_path_data& old_data = local_map[data_row][data_column];

			if (old_data.is_reached)
			{
				if (old_data.visible_enemy_can_attack && !enemy_can_attack)
					continue;
				if ((old_data.visible_enemy_can_attack || !enemy_can_attack) && old_data.move_cost <= new_point.move_cost)
					continue;
			}

			t_adventure_path_data& map_data = m_path_map.get(new_point, false);

			if (at_sea)
			{
				if (!m_map->is_ocean(new_point))
					continue;
			}
			else if (!new_point.on_bridge && !m_map->is_land(new_point))
				continue;

			// Two straight steps around a corner are one diagonal step.
			if (enemy_can_attack && column <= 1 && row <= 1 && point != start && point.previous == start && !is_diagonal
			    && start.on_bridge == new_point.on_bridge
			    && (clockwise(new_point.direction, 2) == point.direction
			        || counter_clockwise(new_point.direction, 2) == point.direction))
			{
				new_point.previous = start;
				new_point.move_cost = 3;
				if (counter_clockwise(new_point.direction, 2) == point.direction)
					new_point.direction = counter_clockwise(new_point.direction, 1);
				else
					new_point.direction = clockwise(new_point.direction, 1);
			}
			if (view.compare_point(map_data, new_point))
				continue;
			old_data = new_point;
			view.set_point(map_data, new_point);
			if (blocked[direction])
				continue;

			std::vector<t_adventure_path_point>::iterator place
			    = std::lower_bound(stack.begin(), stack.end(), new_point, t_compare_move_cost());

			stack.insert(place, new_point);
		}
	}
}

// Marks what the enemies in a part of the map reach. Which enemies count depends
// on the type of the search.
//
// Evidence: the debug build has the first army in a local. With it the function is the one of the
// Chinese edition, but for the line of the timer, which is 503 there. That edition decides the
// parentheses of the two iterators: with `=` at either one its compiler gives other code.
VA(0x00498460, 0x3a0)
void t_adventure_enemy_marker::mark_enemies(t_adv_map_point const& point, int row_count, int column_count)
{
	if (m_path_type == k_path_search_enemy_attack || m_path_type == k_path_search_open
	    || m_path_type == k_path_search_shown_danger || m_path_type == k_path_search_unknown_14)
		return;
	if (m_path_type == k_path_search_guard_danger || m_path_type == k_path_search_danger)
	{
		t_army* army = m_army->get_army();

		if (army != NULL)
			mark_enemy(m_army->get_army(), t_actual_enemy_data_view(), m_army->get_anti_stealth_level());
		return;
	}

	std::list<t_counted_ptr<t_army> >::iterator i(m_map->get_armies_begin());
	std::list<t_counted_ptr<t_army> >::iterator end(m_map->get_armies_end());
	t_player*                                   owner = m_army->get_owner();
	int                                         team = owner != NULL ? owner->get_team() : k_no_team;
	t_skill_mastery                             stealth = m_army->get_stealth_level();
	int                                         level = point.level;
	int                                         end_column = point.column + column_count;
	int                                         end_row = point.row + row_count;

#line 501
	PROFILE_BLOCK("mark enemies");

	for (; i != end; i++)
	{
		t_army*                army = *i;
		t_adv_map_point const& position = army->get_position();

		if (position.level != level)
			continue;
		if (position.row < point.row || position.row >= end_row || position.column < point.column || position.column >= end_column)
			continue;
		if (same_team(army->get_owner(), owner) || army->is_graveyard() || army->empty())
			continue;
		mark_enemy(army, t_actual_enemy_data_view(), stealth);
		if (!army->hidden_by_fog_of_war(team))
			mark_enemy(army, t_visible_enemy_data_view(), stealth);
	}
}

VA(0x00498820, 0x13)
void t_adventure_enemy_marker::set_army(t_creature_array* army)
{
	if (m_army == army)
		return;
	m_army = army;
	m_initialized = false;
}

VA(0x00498840, 0x15)
void t_adventure_enemy_marker::set_path_type(t_path_search_type type)
{
	if (m_path_type == type)
		return;
	m_initialized = false;
	m_path_type = type;
}
