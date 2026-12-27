// The search for the ways over the battlefield: a cell after the other, the cheapest first.
#ifndef COMBAT_PATH_FINDER_BASE_H
#define COMBAT_PATH_FINDER_BASE_H

#include <functional>
#include <queue>
#include <vector>

#include "fixed_ints.h"
#include "combat_path.h"
#include "isometric_map.h"
#include "map_point_2d.h"

class t_battlefield;
class t_combat_footprint;
class t_combat_object_base;

i32 const k_step_cost = 100; // of a step on good ground; a diagonal one costs half more

// What stands on a cell.
struct t_combat_path_blockage
{
	u32 is_obstacle : 1;
	u32 is_blocked  : 1;
	u32 is_tower    : 1;
	u32 is_wall     : 1;
};

class t_combat_path_blockage_map : public t_isometric_map<t_combat_path_blockage>
{
public:
	t_combat_path_blockage_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_combat_path_blockage const& value)
		: t_isometric_map<t_combat_path_blockage>(size, tile_height, view_size, value)
	{
	}

	void                   mark_obstacles(t_battlefield& battlefield); // that stay for the whole combat
	t_combat_path_blockage can_place(t_map_point_2d const& point, t_combat_footprint const& footprint) const;
	void                   mark(t_map_point_2d const& point, t_combat_footprint const& footprint, t_combat_path_blockage blockage);
};

class t_combat_path_map : public t_isometric_map<t_combat_path_data>
{
public:
	t_combat_path_map(i32 size);

	void init_map(t_battlefield const& battlefield, t_combat_path_blockage_map const& blockage_map,
               t_combat_footprint const& footprint);
	void mark_obstacle(t_combat_object_base const& object, t_combat_path_blockage const& blockage);

protected:
	i32 m_footprint_size;
};

class t_combat_path_queue
	: public std::priority_queue<t_combat_path_point, std::vector<t_combat_path_point>, std::greater<t_combat_path_point> >
{
public:
	void clear()
	{
		c.clear();
	}
};

class t_combat_path_finder_base
{
public:
	t_combat_path_finder_base(i32 size);

	t_combat_path_data const& get_data(t_map_point_2d const& point)
	{
		generate_paths();
		return m_map.get(point);
	}
	bool get_path(t_map_point_2d point, t_combat_path& path); // false if there is no way
	i32  get_row_end(i32 row) const
	{
		return m_map.get_row_end(row);
	}
	i32  get_row_start(i32 row) const
	{
		return m_map.get_row_start(row);
	}
	i32  get_size() const
	{
		return m_map.get_size();
	}

protected:
	virtual void generate_paths() = 0;

	void clear_map(t_battlefield const& battlefield, t_combat_path_blockage_map const& blockage_map,
                t_combat_footprint const& footprint)
	{
		m_map.init_map(battlefield, blockage_map, footprint);
	}
	void mark_reachable_points(t_combat_footprint const& footprint);
	void push(t_combat_path_point const& point);
	void push_first_point(t_map_point_2d const& point);

	bool                m_is_initialized;
	t_combat_path_queue m_queue;
	t_combat_path_map   m_map;
};

#endif
