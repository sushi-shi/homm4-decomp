// A rectangle of cells of a map. The bottom row and the right column lie outside.
//
// Evidence: the debug map has the name of the class and of the functions top_right and bottom_left. The comparison
// 0x005E8530 takes the members in the order of these names.
#ifndef MAP_RECT_2D_H
#define MAP_RECT_2D_H

#include "map_point_2d.h"

struct t_map_rect_2d
{
	t_map_rect_2d()
		: top(0), left(0), bottom(0), right(0)
	{
	}
	t_map_rect_2d(int new_top, int new_left, int new_bottom, int new_right)
		: top(new_top), left(new_left), bottom(new_bottom), right(new_right)
	{
	}

	t_map_point_2d top_left() const
	{
		return t_map_point_2d(top, left);
	}

	int top;
	int left;
	int bottom;
	int right;
};

inline bool intersect(t_map_rect_2d const& left, t_map_rect_2d const& right)
{
	return left.left < right.right && right.left < left.right && left.top < right.bottom && right.top < left.bottom;
}

inline t_map_rect_2d intersection(t_map_rect_2d const& left, t_map_rect_2d const& right)
{
	return t_map_rect_2d(left.top > right.top ? left.top : right.top, left.left > right.left ? left.left : right.left,
	                     left.bottom < right.bottom ? left.bottom : right.bottom,
	                     left.right < right.right ? left.right : right.right);
}

#endif
