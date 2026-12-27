// How a file holds a point with a level: row, column and level. The operators of t_adv_map_point
// stand in its own header.
#ifndef STREAMBUF_ADV_MAP_POINT_H
#define STREAMBUF_ADV_MAP_POINT_H

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "streambuf_map_point_2d.h"

inline std::streambuf& operator>>(std::streambuf& stream, t_level_map_point_2d& point)
{
	t_level_map_point_2d result;

	stream >> static_cast<t_map_point_2d&>(result);
	result.level = get<i32>(stream);
	point = result;
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_level_map_point_2d const& point)
{
	stream << static_cast<t_map_point_2d const&>(point);
	put<i32>(stream, point.level);
	return stream;
}

#endif
