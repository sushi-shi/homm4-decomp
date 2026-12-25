// The search for the ways over the battlefield: a cell after the other, the cheapest first.
//
// Evidence: the classes and functions have the names of the debug build. The constructors
// 0x0060e230 and 0x0060e600 and push_first_point (0x0060e7a0) give the layouts; the names of the
// members and bits are ours.
#ifndef COMBAT_PATH_FINDER_BASE_H
#define COMBAT_PATH_FINDER_BASE_H

#include <functional>
#include <queue>
#include <vector>

#include "isometric_map.h"
#include "map_point_2d.h"

class t_battlefield;
class t_combat_footprint;
class t_combat_object_base;

int const k_step_cost = 100; // of a step on good ground; a diagonal one costs half more

// What a creature would find if it stood on a cell.
struct t_combat_path_data
{
	unsigned short move_cost;    // of a step onto the cell
	unsigned short blocked_cost; // since the last cell on which the creature could stop
	unsigned int   cost;         // since the start; in the debug build a number of 16 bits

	unsigned int is_reached      : 1;
	unsigned int can_land        : 1; // the creature covers the cell if it stops at landing_point
	unsigned int is_obstacle     : 1; // others stand there, so that the creature cannot stop
	unsigned int is_blocked      : 1;
	unsigned int is_off_map      : 1;
	unsigned int is_tower        : 1;
	unsigned int is_wall         : 1;
	unsigned int is_in_attack_reach : 1; // near enough for an attack of the turn, whether or not the creature can stop there
	unsigned int attack_distance : 5; // in halves of a cell, from the last one that is_reached
	int          direction       : 5; // of the last step

	t_map_point_2d last_point; // from which the way leads here, -1 at the start
	t_map_point_2d landing_point;
}; // SIZE(t_combat_path_data, 0x1c)

inline bool operator>(t_combat_path_data const& left, t_combat_path_data const& right)
{
	return left.cost > right.cost;
}

struct t_combat_path_point : public t_combat_path_data, public t_map_point_2d
{
	t_combat_path_point()
	{
	}
	t_combat_path_point(t_map_point_2d const& point)
		: t_map_point_2d(point)
	{
	}
	t_combat_path_point(t_map_point_2d const& point, t_combat_path_data const& data)
		: t_combat_path_data(data), t_map_point_2d(point)
	{
	}
}; // SIZE(t_combat_path_point, 0x24)

// The last step comes first.
class t_combat_path : public std::vector<t_combat_path_point>
{
}; // SIZE(t_combat_path, 0x10)

// What stands on a cell.
struct t_combat_path_blockage
{
	unsigned int is_obstacle : 1;
	unsigned int is_blocked  : 1;
	unsigned int is_tower    : 1;
	unsigned int is_wall     : 1;
}; // SIZE(t_combat_path_blockage, 0x4)

class t_combat_path_blockage_map : public t_isometric_map<t_combat_path_blockage>
{
public:
	t_combat_path_blockage_map(int size, int tile_height, t_screen_point const& view_size, t_combat_path_blockage const& value)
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
	t_combat_path_map(int size);

	void init_map(t_battlefield const& battlefield, t_combat_path_blockage_map const& blockage_map,
	              t_combat_footprint const& footprint);
	void mark_obstacle(t_combat_object_base const& object, t_combat_path_blockage const& blockage);

protected:
	int m_footprint_size;
};

class t_combat_path_queue
	: public std::priority_queue<t_combat_path_point, std::vector<t_combat_path_point>, std::greater<t_combat_path_point> >
{
public:
	void clear()
	{
		c.clear();
	}
}; // SIZE(t_combat_path_queue, 0x14)

class t_combat_path_finder_base
{
public:
	t_combat_path_finder_base(int size);

	t_combat_path_data const& get_data(t_map_point_2d const& point)
	{
		generate_paths();
		return m_map.get(point);
	}
	bool get_path(t_map_point_2d point, t_combat_path& path); // false if there is no way
	int  get_row_end(int row) const
	{
		return m_map.get_row_end(row);
	}
	int  get_row_start(int row) const
	{
		return m_map.get_row_start(row);
	}
	int  get_size() const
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
}; // SIZE(t_combat_path_finder_base, 0x4c)

#endif
