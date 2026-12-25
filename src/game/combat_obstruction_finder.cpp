#include "precompiled.h"
#include "combat_obstruction_finder.h"

#include "abstract_combat_object.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "combat_footprint.h"
#include "direction.h"
#include "enum_operators.h"
#include "va.h"

#include <assert.h>

int const k_small_creature_size = 2;
int const k_small_footprint_size = 4; // the small creature and the cells around it
int const k_large_footprint_size = 7;
int const k_wall_row = 54; // of a siege; the castle lies at the rows before it

namespace
{

// Stands for a creature of a certain size.
class t_potential_creature : public t_combat_object_base
{
public:
	t_potential_creature(int footprint_size)
	{
		m_footprint_size = footprint_size;
	}

	virtual int  get_footprint_size() const;
	virtual bool is_creature() const;

private:
	int m_footprint_size;
};

VA(0x0060b880, 0x4)
int t_potential_creature::get_footprint_size() const
{
	return m_footprint_size;
}

bool t_potential_creature::is_creature() const
{
	return true;
}

} // namespace

VA(0x0060b890, 0x28)
t_combat_obstruction_finder::t_combat_obstruction_finder(t_battlefield& battlefield, bool is_siege)
	: t_combat_path_finder_base(battlefield.get_size()), m_battlefield(battlefield)
{
	m_is_siege = is_siege;
}

VA(0x0060b8c0, 0x1b7)
void t_combat_obstruction_finder::initialize()
{
	if (m_is_initialized)
		return;
	m_is_initialized = true;

	t_battlefield&            battlefield = m_battlefield;
	t_combat_footprint const& footprint = get_combat_footprint(k_large_footprint_size);
	t_combat_path_blockage    blockage;

	blockage.is_obstacle = false;
	blockage.is_blocked = false;
	blockage.is_tower = false;
	blockage.is_wall = false;

	t_combat_path_blockage_map blockage_map(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, blockage);

	blockage_map.mark_obstacles(battlefield);
	clear_map(battlefield, blockage_map, footprint);

	t_map_point_2d point;

	point.row = m_map.get_size();
	while (point.row--)
	{
		if (m_is_siege && point.row < k_wall_row)
			break;

		int                       end;
		t_combat_path_data const* data;

		point.column = m_map.get_row_start(point.row);
		end = m_map.get_row_end(point.row);
		data = &m_map.get(point);
		while (point.column < end)
		{
			if (!data->is_obstacle)
			{
				push_first_point(point);
				return;
			}
			data++;
			point.column++;
		}
	}
}

// The search for a large creature. It costs nothing until an obstacle is in the way: from there on
// each cell costs 2, a diagonal step 3. So the cells that cost nothing are those that the creature
// can reach.
VA(0x0060ba80, 0x272)
void t_combat_obstruction_finder::generate_paths()
{
	initialize();

	t_combat_path_point point;

	if (m_queue.empty())
		return;
	while (!m_queue.empty())
	{
		point = m_queue.top();
		m_queue.pop();
		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_combat_path_point next(point + get_direction_offset(direction));

			if (!m_map.is_valid(next))
				continue;
			if (m_is_siege && next.row < k_wall_row)
				continue;

			int                       cost = 0;
			t_combat_path_data const& data = m_map.get(next);

			if (data.is_blocked)
				continue;
			if (data.is_off_map)
				continue;
			if (data.is_obstacle || point.cost > 0)
				cost = 2;
			if (direction & 1)
				cost += cost >> 1;
			next.is_obstacle = data.is_obstacle;
			next.is_off_map = data.is_off_map;
			next.is_blocked = false;
			next.blocked_cost = 0;
			next.cost = point.cost + cost;
			next.is_reached = true;
			next.can_land = !data.is_obstacle;
			next.landing_point = next;
			next.last_point = point;
			next.direction = direction;
			push(next);
		}
	}
	mark_reachable_points(get_combat_footprint(k_large_footprint_size));
}

VA(0x0060bd00, 0x165)
t_map_point_2d t_combat_obstruction_finder::find_closest_point(t_map_point_2d const& point) const
{
	bool                      found = false;
	t_map_point_2d            start;
	t_map_point_2d            result;
	t_combat_footprint const& footprint = get_combat_footprint(k_small_footprint_size);
	t_map_point_2d            offset;
	t_map_point_2d            position;
	t_map_point_2d            closest;
	bool const*               cells = footprint.get();
	unsigned int              best_cost;

	start.column = point.column - 1;
	start.row = point.row - 1;
	result = point;
	for (offset.row = 0; offset.row < k_small_footprint_size; offset.row++)
	{
		for (offset.column = 0; offset.column < k_small_footprint_size; offset.column++)
		{
			if (!*cells++)
				continue;
			position = start + offset;
			if (!m_map.is_valid(position))
				continue;
			closest = position;

			t_combat_path_data const* data = &m_map.get(position);

			if (data->can_land)
			{
				closest = data->landing_point;
				data = &m_map.get(closest);
			}
			if (data->is_blocked || data->is_off_map)
				continue;
			if (found && best_cost <= data->cost)
				continue;
			found = true;
			result = closest;
			best_cost = data->cost;
			if (best_cost == 0)
				return result;
		}
	}
	return result;
}

// Looks for a cell on which a small creature can stand, but which a large one does not reach.
VA(0x0060be70, 0x173)
bool t_combat_obstruction_finder::find_obstruction(t_map_point_2d& result)
{
	t_potential_creature creature(k_small_creature_size);
	t_map_point_2d       point;
	t_map_point_2d       closest; // Dead in retail (never used)

	generate_paths();
	point.row = m_map.get_size();
	while (point.row--)
	{
		int                       end;
		t_combat_path_data const* data;

		point.column = m_map.get_row_start(point.row);
		end = m_map.get_row_end(point.row);
		data = &m_map.get(point);
		while (point.column < end)
		{
			if (data->cost > 0 || data->is_blocked || data->is_off_map)
			{
				if (m_battlefield.can_place(creature, point))
				{
					result = find_closest_point(point);
					if (m_map.get(result).cost > 0)
						return true;
				}
			}
			data++;
			point.column++;
		}
	}
	return false;
}

VA(0x0060c020, 0xdb)
void t_combat_obstruction_finder::get_path(t_map_point_2d const& point, t_combat_path& path)
{
	t_map_point_2d last_point = point;

	generate_paths();

	t_combat_path_data const* data = &m_map.get(point);

	assert(data->is_reached);
	path.push_back(t_combat_path_point(point));
	while (data->cost > 0)
	{
		last_point = data->last_point;
		path.push_back(t_combat_path_point(last_point));
		data = &m_map.get(last_point);
	}
}

VA(0x0060c100, 0x116)
void t_combat_obstruction_finder::seed(t_map_point_2d const& point)
{
	push_first_point(point);

	t_map_point_2d       position;
	t_potential_creature creature(k_large_footprint_size);

	position.row = m_map.get_size();
	while (position.row--)
	{
		int                 end;
		t_combat_path_data* data;

		position.column = m_map.get_row_start(position.row);
		end = m_map.get_row_end(position.row);
		data = &m_map.get(position);
		while (position.column < end)
		{
			if (!data->is_blocked && !data->is_off_map && data->is_obstacle)
				data->is_obstacle = !m_battlefield.can_place(creature, position);
			position.column++;
			data++;
		}
	}
}
