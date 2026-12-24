// What the path finders of the battlefield have in common: a map with the ways that they found, and a map of what stands in the
// way.
//
// Evidence: init_map (0x0060E380), mark_obstacle (0x0060E4A0), push_first_point (0x0060E7A0), mark_reachable_points (0x0060E9F0)
// and mark_obstacles (0x0060ECB0) use the members. The names of the classes and functions are those of the debug map, the
// members are ours.
#ifndef COMBAT_PATH_FINDER_BASE_H
#define COMBAT_PATH_FINDER_BASE_H

#include <vector>

#include "isometric_map.h"
#include "map_point_2d.h"

class t_battlefield;
class t_combat_footprint;
class t_combat_object_base;
class t_combat_path;

struct t_combat_path_blockage
{
	unsigned is_blocked   : 1;
	unsigned is_forbidden : 1; // a cell that nobody can enter
	unsigned is_gate      : 1;
	unsigned is_moat      : 1;
};

struct t_combat_path_data
{
	t_combat_path_data()
	{
	}

	short          unknown_00;
	short          unknown_02;
	int            cost;
	unsigned       is_visited   : 1;
	unsigned       is_covered   : 1; // by the footprint at a visited place
	unsigned       is_blocked   : 1;
	unsigned       is_forbidden : 1;
	unsigned       is_off_map   : 1;
	unsigned       is_gate      : 1;
	unsigned       is_moat      : 1;
	unsigned       unknown_7    : 1;
	unsigned       unknown_8    : 5;
	t_map_point_2d previous;
	t_map_point_2d covered_from; // the visited place
};

struct t_combat_path_point : public t_combat_path_data
{
	t_combat_path_point()
	{
	}
	t_combat_path_point(t_map_point_2d const& new_point);
	t_combat_path_point(t_map_point_2d const& new_point, t_combat_path_data const& data);

	t_map_point_2d point;
};

class t_combat_path_queue
{
public:
	t_combat_path_queue();

	void clear();

protected:
	std::vector<t_combat_path_point> m_points;
};

class t_combat_path_blockage_map : public t_isometric_map<t_combat_path_blockage>
{
public:
	t_combat_path_blockage_map(int size, int tile_height, t_screen_point const& view_size, t_combat_path_blockage const& value)
		: t_isometric_map<t_combat_path_blockage>(size, tile_height, view_size, value)
	{
	}

	t_combat_path_blockage can_place(t_map_point_2d const& position, t_combat_footprint const& footprint) const;
	void                   mark(t_map_point_2d const& position, t_combat_footprint const& footprint, t_combat_path_blockage blockage);
	void                   mark_obstacles(t_battlefield& battlefield);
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

class t_combat_path_finder_base
{
public:
	t_combat_path_finder_base(int size);

	t_combat_path_data const& get_data(t_map_point_2d const& point)
	{
		generate_paths();
		return m_map.get(point);
	}
	bool                      get_path(t_map_point_2d point, t_combat_path& path);
	int                       get_row_end(int row) const
	{
		return m_map.get_row_end(row);
	}
	int                       get_row_start(int row) const
	{
		return m_map.get_row_start(row);
	}
	int                       get_size() const
	{
		return m_map.get_size();
	}

protected:
	virtual void generate_paths() = 0;

	void mark_reachable_points(t_combat_footprint const& footprint);
	void push(t_combat_path_point const& point);
	void push_first_point(t_map_point_2d const& point);

	bool                m_is_initialized;
	t_combat_path_queue m_queue;
	bool                m_unknown_18;
	t_combat_path_map   m_map;
};

#endif
