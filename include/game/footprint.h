// The cells that an object covers on the adventure map, counted from its top left cell.
#ifndef FOOTPRINT_H
#define FOOTPRINT_H

struct t_map_point_2d;

class t_footprint
{
public:
	virtual ~t_footprint();

	virtual bool           are_any_cells_flat() const;
	virtual bool           are_any_cells_impassable() const;
	virtual int            get_vertex_height(t_map_point_2d const& point) const;
	virtual t_map_point_2d get_size() const = 0;
	virtual bool           is_cell_flat(t_map_point_2d const& point) const = 0;
	virtual bool           is_cell_impassable(t_map_point_2d const& point) const = 0;
	virtual bool           is_left_edge_blocked(t_map_point_2d const& point, bool flag) const;
	virtual bool           is_left_edge_trigger(t_map_point_2d const& point) const = 0;
	virtual bool           is_right_edge_blocked(t_map_point_2d const& point, bool flag) const;
	virtual bool           is_right_edge_trigger(t_map_point_2d const& point) const = 0;
	virtual bool           is_trigger_cell(t_map_point_2d const& point) const = 0;

	// Each edge has two flags. What tells them apart is not known yet.
	bool is_edge_blocked(t_map_point_2d const& point, bool right_edge, bool flag) const
	{
		if (right_edge)
			return is_right_edge_blocked(point, flag);
		return is_left_edge_blocked(point, flag);
	}
};

#endif
