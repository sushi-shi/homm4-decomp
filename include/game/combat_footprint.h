// The cells that an object of a certain size covers in combat.
//
// Evidence: partial. set_influence (0x005F1CC0) runs over the cells of the square, row after row, and get_obstacle_map
// (0x0050E160) copies all members.
#ifndef COMBAT_FOOTPRINT_H
#define COMBAT_FOOTPRINT_H

#include <vector>

struct t_map_point_2d;

class t_combat_footprint
{
public:
	t_combat_footprint(int size);
	t_combat_footprint(t_combat_footprint const& left, t_combat_footprint const& right);

	bool const* operator[](int row) const
	{
		return m_cells.begin() + row * m_size;
	}
	bool const* get() const
	{
		return m_cells.begin();
	}
	int         get_size() const
	{
		return m_size;
	}
	bool        overlaps(t_map_point_2d const& offset, t_combat_footprint const& other) const;

protected:
	t_combat_footprint();

	int               m_size;
	std::vector<bool> m_cells;
};

t_combat_footprint const& get_combat_footprint(int size);
t_combat_footprint const& get_footprint_overlap(int size, int other_size);

#endif
