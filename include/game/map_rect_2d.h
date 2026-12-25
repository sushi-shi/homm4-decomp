// A rectangle of the cells of a map. The bottom row and the right column lie outside.
//
// Evidence: the debug build has the functions, and their sizes there show the two points.
#ifndef MAP_RECT_2D_H
#define MAP_RECT_2D_H

#include "map_point_2d.h"

struct t_map_rect_2d
{
	t_map_rect_2d()
	{
	}
	t_map_rect_2d(t_map_point_2d const& new_top_left, t_map_point_2d const& size)
		: top_left(new_top_left), bottom_right(new_top_left.row + size.row, new_top_left.column + size.column)
	{
	}
	t_map_rect_2d(int new_top, int new_left, int new_bottom, int new_right)
		: top_left(new_top, new_left), bottom_right(new_bottom, new_right)
	{
	}

	int bottom() const
	{
		return bottom_right.row;
	}
	int left() const
	{
		return top_left.column;
	}
	int right() const
	{
		return bottom_right.column;
	}
	int top() const
	{
		return top_left.row;
	}
	int height() const
	{
		return bottom_right.row - top_left.row;
	}
	int width() const
	{
		return bottom_right.column - top_left.column;
	}
	t_map_point_2d top_right() const
	{
		return t_map_point_2d(top_left.row, bottom_right.column);
	}
	t_map_point_2d bottom_left() const
	{
		return t_map_point_2d(bottom_right.row, top_left.column);
	}
	void merge(t_map_rect_2d const& other)
	{
		if (top_left.column > other.top_left.column)
			top_left.column = other.top_left.column;
		if (top_left.row > other.top_left.row)
			top_left.row = other.top_left.row;
		if (bottom_right.column < other.bottom_right.column)
			bottom_right.column = other.bottom_right.column;
		if (bottom_right.row < other.bottom_right.row)
			bottom_right.row = other.bottom_right.row;
	}

	t_map_point_2d top_left;
	t_map_point_2d bottom_right;
}; // SIZE(t_map_rect_2d, 0x10)

inline bool operator==(t_map_rect_2d const& left, t_map_rect_2d const& right)
{
	return left.bottom() == right.bottom() && left.left() == right.left() && left.right() == right.right()
	       && left.top() == right.top();
}

inline bool intersect(t_map_rect_2d const& left, t_map_rect_2d const& right)
{
	return left.left() < right.right() && right.left() < left.right() && left.top() < right.bottom()
	       && right.top() < left.bottom();
}

inline t_map_rect_2d intersection(t_map_rect_2d const& left, t_map_rect_2d const& right)
{
	return t_map_rect_2d(left.top() > right.top() ? left.top() : right.top(),
	                     left.left() > right.left() ? left.left() : right.left(),
	                     left.bottom() < right.bottom() ? left.bottom() : right.bottom(),
	                     left.right() < right.right() ? left.right() : right.right());
}

// Around both.
inline t_map_rect_2d get_extent(t_map_rect_2d const& left, t_map_rect_2d const& right)
{
	t_map_rect_2d result = left;

	result.merge(right);
	return result;
}

#endif
