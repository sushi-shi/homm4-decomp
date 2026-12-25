// The cells that an object of a certain size covers in combat: a square with rounded corners.
#ifndef COMBAT_FOOTPRINT_H
#define COMBAT_FOOTPRINT_H

#include <vector>

struct t_map_point_2d;

class t_combat_footprint
{
public:
	t_combat_footprint(int size);
	// The positions of the second one, seen from the first, at which the two overlap. They begin at
	// 1 - the size of the second one.
	t_combat_footprint(t_combat_footprint const& left, t_combat_footprint const& right);

	bool const* operator[](int row) const
	{
		return reinterpret_cast<bool const*>(m_cells.begin()) + row * m_size;
	}
	bool const* get() const
	{
		return reinterpret_cast<bool const*>(m_cells.begin());
	}
	int get_size() const
	{
		return m_size;
	}
	// The position is that of this one, seen from the other.
	bool overlaps(t_map_point_2d const& position, t_combat_footprint const& other) const;

protected:
	t_combat_footprint();

	int                        m_size;
	std::vector<unsigned char> m_cells; // row after row, not 0 for a cell that is covered
};

t_combat_footprint const& get_combat_footprint(int size);
t_combat_footprint const& get_footprint_overlap(int left_size, int right_size);

#endif
