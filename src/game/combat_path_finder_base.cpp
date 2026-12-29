#include "precompiled.h"
#include "combat_path_finder_base.h"

#include <memory.h>

#include "abstract_combat_object.h"
#include "adv_map_point.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "map_rect_2d.h"
#include "stationary_combat_object.h"

VA(0x0060e230, 0x148)
t_combat_path_map::t_combat_path_map(int size)
{
	initialize(size, k_combat_tile_height, k_battlefield_size, t_combat_path_data());
	m_footprint_size = 0;
}

VA(0x0060e380, 0x117)
void t_combat_path_map::init_map(t_battlefield const& battlefield, t_combat_path_blockage_map const& blockage_map,
                                 t_combat_footprint const& footprint)
{
	t_map_point_2d         point;
	int                    size = footprint.get_size();
	t_combat_path_blockage blockage;

	point.row = get_size();
	m_footprint_size = size;
	while (point.row--)
	{
		int end;

		point.column = get_row_start(point.row);
		end = get_row_end(point.row);

		t_combat_path_data* data = &get(point);

		memset(data, 0, get_row_size(point.row) * sizeof(t_combat_path_data));
		while (point.column < end)
		{
			data->is_off_map = battlefield.off_map(size, point);
			if (data->is_off_map)
				data->is_obstacle = true;
			else
			{
				blockage = blockage_map.can_place(point, footprint);
				data->is_obstacle = blockage.is_obstacle;
				data->is_blocked = blockage.is_blocked;
				data->is_tower = blockage.is_tower;
				data->is_wall = blockage.is_wall;
			}
			point.column++;
			data++;
		}
	}
}

VA(0x0060e4a0, 0x152)
void t_combat_path_map::mark_obstacle(t_combat_object_base const& object, t_combat_path_blockage const& blockage)
{
	int size = object.get_footprint_size();

	if (size < 1)
		return;

	t_map_point_2d           position = object.get_cell_position();
	t_combat_creature const* creature = dynamic_cast<t_combat_creature const*>(&object);

	if (creature != NULL && creature->is_in_tower())
	{
		t_stationary_combat_object const* tower = creature->get_tower();

		size = tower->get_footprint_size();
		position = tower->get_cell_position();
	}

	t_combat_footprint const& footprint = get_footprint_overlap(size, m_footprint_size);
	bool const*               cells = footprint.get();
	t_map_point_2d            offset;
	t_map_point_2d            point;

	assert(footprint.get_size() == size + m_footprint_size - 1);
	for (offset.row = 1 - m_footprint_size; offset.row < size; offset.row++)
	{
		for (offset.column = 1 - m_footprint_size; offset.column < size; offset.column++)
		{
			if (!*cells++)
				continue;

			point = position + offset;
			if (!is_valid(point))
				continue;

			t_combat_path_data& data = get(point);

			if (blockage.is_tower)
				data.is_tower = true;
			if (blockage.is_obstacle)
				data.is_obstacle = true;
			if (blockage.is_wall)
				data.is_wall = true;
		}
	}
}

VA(0x0060e600, 0x191)
t_combat_path_finder_base::t_combat_path_finder_base(int size)
	: m_map(size)
{
	m_is_initialized = false;
}

VA(0x0060e7a0, 0x152)
void t_combat_path_finder_base::push_first_point(t_map_point_2d const& point)
{
	t_combat_path_point first(point);

	first.move_cost = k_step_cost;
	first.cost = 0;
	first.is_reached = true;
	first.can_land = true;
	first.is_blocked = false;
	first.is_off_map = false;
	first.blocked_cost = 0;
	first.landing_point = first;
	first.is_obstacle = false;
	first.last_point.row = -1;
	first.last_point.column = -1;
	first.is_tower = false;
	first.is_wall = false;
	first.is_in_attack_reach = false;
	first.attack_distance = 0;
	m_queue.push(first);
	m_map.get(first) = first;
}

VA(0x0060e900, 0xeb)
void t_combat_path_finder_base::push(t_combat_path_point const& point)
{
	t_combat_path_data& data = m_map.get(t_level_map_point_2d(point, 0));

	if (data.is_reached && data.cost <= point.cost)
		return;
	m_queue.push(point);
	data = point;
}

VA(0x0060e9f0, 0x170)
void t_combat_path_finder_base::mark_reachable_points(t_combat_footprint const& footprint)
{
	t_map_point_2d point;
	int            size = footprint.get_size();
	t_map_point_2d offset;
	t_map_point_2d position;

	point.row = m_map.get_size();
	while (point.row--)
	{
		int end;

		point.column = m_map.get_row_start(point.row);
		end = m_map.get_row_end(point.row);
		for (; point.column < end; point.column++)
		{
			t_combat_path_data const& data = m_map.get(point);

			if (!data.is_reached || data.is_obstacle)
				continue;

			int         cost = data.cost;
			bool const* cells = footprint.get();

			for (offset.row = 0; offset.row < size; offset.row++)
			{
				offset.column = 0;
				for (offset.column = 0; offset.column < size; offset.column++)
				{
					if (!*cells++)
						continue;

					position = point + offset;

					t_combat_path_data& covered = m_map.get(position);

					if (covered.can_land)
					{
						int old_cost = m_map.get(covered.landing_point).cost;

						if (cost >= old_cost)
							continue;
					}
					covered.landing_point = point;
					covered.can_land = true;
				}
			}
		}
	}
}

VA(0x0060eb60, 0x143)
bool t_combat_path_finder_base::get_path(t_map_point_2d point, t_combat_path& path)
{
	generate_paths();
	path.clear();

	t_combat_path_data data = m_map.get(point);

	if (!data.is_reached)
		return false;
	while (data.last_point.column >= 0)
	{
		path.push_back(t_combat_path_point(point, data));
		point = data.last_point;
		assert(data.cost >= m_map.get(point).cost);
		data = m_map.get(point);
	}
	return path.size() > 0;
}

// Retail bug: is_blocked is not set in the three blockages, so that every obstacle gets what the
// stack holds. If that is true, t_combat_obstruction_finder takes the obstacle for the edge of the
// map and cuts no way through it. The other searches do not ask.
VA(0x0060ecb0, 0x211)
void t_combat_path_blockage_map::mark_obstacles(t_battlefield& battlefield)
{
	t_combat_object_list::const_iterator stop = battlefield.objects_end();
	t_combat_object_list::const_iterator iterator = battlefield.objects_begin();
	t_combat_path_blockage               blockage;

	blockage.is_obstacle = true;
	blockage.is_tower = false;
	blockage.is_wall = false;
	for (; iterator != stop; iterator++)
	{
		t_abstract_combat_object const* object = iterator->get();

		if (!object->blocks_movement())
			continue;
		if (!object->is_permanent())
			continue;
		mark(object->get_cell_position(), object->get_footprint(), blockage);
	}

	t_stationary_combat_object_list::iterator stationary_object;
	t_stationary_combat_object_list::iterator stationary_stop;
	t_combat_path_blockage                    tower_blockage;
	t_combat_path_blockage                    wall_blockage;

	stationary_object = battlefield.castle_begin();
	stationary_stop = battlefield.castle_end();
	tower_blockage.is_obstacle = false;
	tower_blockage.is_tower = true;
	tower_blockage.is_wall = false;
	wall_blockage.is_obstacle = true;
	wall_blockage.is_tower = false;
	wall_blockage.is_wall = true;
	for (; stationary_object != stationary_stop; stationary_object++)
	{
		t_stationary_combat_object const* object = stationary_object->get();

		switch (object->get_obstacle_type())
		{
		case k_obstacle_castle_wall:
			mark(object->get_cell_position(), object->get_footprint(), wall_blockage);
			break;
		case k_obstacle_castle_tower:
			mark(object->get_cell_position(), object->get_footprint(), tower_blockage);
			break;
		}
	}

	t_map_point_2d point;

	point.row = get_size();
	while (point.row--)
	{
		int end = get_row_end(point.row);

		for (point.column = get_row_start(point.row); point.column < end; point.column++)
		{
			if (battlefield.get_cell(point).is_forbidden())
			{
				t_combat_path_blockage& cell = get(point);

				cell.is_obstacle = true;
				cell.is_blocked = true;
			}
		}
	}
}

VA(0x0060eed0, 0xc4)
t_combat_path_blockage t_combat_path_blockage_map::can_place(t_map_point_2d const& point, t_combat_footprint const& footprint) const
{
	t_combat_path_blockage result;
	int                    size = footprint.get_size();
	t_map_point_2d         offset;
	t_map_point_2d         position;
	bool const*            cells = footprint.get();

	result.is_obstacle = false;
	result.is_blocked = false;
	result.is_tower = false;
	result.is_wall = false;
	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cells++)
				continue;

			position = point + offset;
			if (!is_valid(position))
			{
				result.is_obstacle = true;
				result.is_blocked = true;
				return result;
			}

			t_combat_path_blockage const& blockage = get(position);

			if (blockage.is_obstacle)
				result.is_obstacle = true;
			if (blockage.is_tower)
				result.is_tower = true;
			if (blockage.is_wall)
				result.is_wall = true;
			if (blockage.is_blocked)
				result.is_blocked = true;
		}
	}
	return result;
}

VA(0x0060efa0, 0xa0)
void t_combat_path_blockage_map::mark(t_map_point_2d const& point, t_combat_footprint const& footprint,
                                      t_combat_path_blockage blockage)
{
	t_map_point_2d position;
	t_map_rect_2d  rect;
	bool const*    cells = footprint.get();
	int            size = footprint.get_size();

	rect.top_left = point;
	rect.bottom_right.row = point.row + size;
	rect.bottom_right.column = point.column + size;
	for (position.row = rect.top(); position.row < rect.bottom(); position.row++)
	{
		for (position.column = rect.left(); position.column < rect.right(); position.column++)
		{
			if (!*cells++)
				continue;
			if (is_valid(position))
				get(position) = blockage;
		}
	}
}
