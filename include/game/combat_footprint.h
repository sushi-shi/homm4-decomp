// The cells that an object of a certain size covers in combat: a square with rounded corners.
#ifndef COMBAT_FOOTPRINT_H
#define COMBAT_FOOTPRINT_H

#include <vector>

struct t_map_point_2d;

class t_combat_footprint
{
public:
	// A cell belongs to the footprint if the square of the distance from the middle of the cell to
	// that of the footprint, counted in halves of a cell, is at most size * size + 2. The sizes 1
	// to 7:
	//
	//     #   # #   # # #   # # # #   . # # # .   . # # # # .   . . # # # . .
	//         # #   # # #   # # # #   # # # # #   # # # # # #   . # # # # # .
	//               # # #   # # # #   # # # # #   # # # # # #   # # # # # # #
	//                       # # # #   # # # # #   # # # # # #   # # # # # # #
	//                                 . # # # .   # # # # # #   # # # # # # #
	//                                             . # # # # .   . # # # # # .
	//                                                           . . # # # . .
	t_combat_footprint(int size);
	// The positions of the second one, seen from the first, at which the two overlap. They begin at
	// 1 - the size of the second one.
	//
	//     size 5 and size 3        -2 . # # # # # .
	//                              -1 # # # # # # #
	//     (0, 0): the upper left    0 # # # # # # #
	//     corners lie together      1 # # # # # # #
	//                               2 # # # # # # #
	//                               3 # # # # # # #
	//                               4 . # # # # # .
	//                                -2-1 0 1 2 3 4
	t_combat_footprint(t_combat_footprint const& left, t_combat_footprint const& right);

	bool const* operator[](int row) const
	{
		return m_cells.begin() + row * m_size;
	}
	int get_size() const
	{
		return m_size;
	}
	bool const* get() const
	{
		return m_cells.begin();
	}
	// The position is that of this one, seen from the other.
	bool overlaps(t_map_point_2d const& position, t_combat_footprint const& other) const;

protected:
	t_combat_footprint();

	int               m_size;
	std::vector<bool> m_cells; // row after row, true for a cell that is covered
}; // SIZE(t_combat_footprint, 0x14)

t_combat_footprint const& get_combat_footprint(int size);
t_combat_footprint const& get_footprint_overlap(int left_size, int right_size);

#endif
