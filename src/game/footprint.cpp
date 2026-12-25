#include "precompiled.h"

#include "footprint.h"
#include "map_point_2d.h"
#include "va.h"

VA(0x0071ca20, 0x7)
t_footprint::~t_footprint()
{
}

VA(0x0071ca30, 0x73)
bool t_footprint::are_any_cells_flat() const
{
	t_map_point_2d size = get_size();
	t_map_point_2d point;

	for (point.column = 0; point.column < size.column; point.column++)
	{
		for (point.row = 0; point.row < size.row; point.row++)
		{
			if (is_cell_flat(point))
				return true;
		}
	}
	return false;
}

VA(0x0071cab0, 0x73)
bool t_footprint::are_any_cells_impassable() const
{
	t_map_point_2d size = get_size();
	t_map_point_2d point;

	for (point.column = 0; point.column < size.column; point.column++)
	{
		for (point.row = 0; point.row < size.row; point.row++)
		{
			if (is_cell_impassable(point))
				return true;
		}
	}
	return false;
}

// Evidence: folded with t_creature_stack::get_experience_value at 0x00826190.
int t_footprint::get_vertex_height(t_map_point_2d const& point) const
{
	return 0;
}

// Evidence: this and is_right_edge_blocked were folded with
// t_creature_stack::set_spell at 0x00652640.
bool t_footprint::is_left_edge_blocked(t_map_point_2d const& point, bool on_ground) const
{
	return false;
}

bool t_footprint::is_right_edge_blocked(t_map_point_2d const& point, bool on_ground) const
{
	return false;
}
