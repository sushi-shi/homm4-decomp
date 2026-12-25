// How a file holds a point of the adventure map: row, column, level, and if it is on a bridge.
#ifndef STREAMBUF_ADV_MAP_POINT_H
#define STREAMBUF_ADV_MAP_POINT_H

#include "adv_map_point.h"
#include "streambuf_map_point_2d.h"

inline std::streambuf& operator>>(std::streambuf& stream, t_level_map_point_2d& point)
{
	t_level_map_point_2d result;

	stream >> static_cast<t_map_point_2d&>(result);
	result.level = get<long>(stream);
	point = result;
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_level_map_point_2d const& point)
{
	stream << static_cast<t_map_point_2d const&>(point);
	put<long>(stream, point.level);
	return stream;
}

inline std::streambuf& operator>>(std::streambuf& stream, t_adv_map_point& point)
{
	point.row = get<long>(stream);
	point.column = get<long>(stream);
	point.level = get<long>(stream);
	point.on_bridge = get<bool>(stream);
	return stream;
}

inline std::streambuf& operator<<(std::streambuf& stream, t_adv_map_point const& point)
{
	put<long>(stream, point.row);
	put<long>(stream, point.column);
	put<long>(stream, point.level);
	put(stream, point.on_bridge);
	return stream;
}

#endif
