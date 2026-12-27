// How a file holds a point: the row and the column, four bytes each.
#ifndef STREAMBUF_MAP_POINT_2D_H
#define STREAMBUF_MAP_POINT_2D_H

#include "fixed_ints.h"
#include "map_point_2d.h"
#include "streambuf_operators.h"

inline std::streambuf& operator>>(std::streambuf& stream, t_map_point_2d& point)
{
	t_map_point_2d result;

	result.row = get<i32>(stream);
	result.column = get<i32>(stream);
	point = result;
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_map_point_2d const& point)
{
	put<i32>(stream, point.row);
	put<i32>(stream, point.column);
	return stream;
}

#endif
