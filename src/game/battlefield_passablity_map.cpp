#include "precompiled.h"

#include "battlefield_passablity_map.h"

#include "screen_point.h"
#include "streambuf_operators.h"

namespace
{
	// Dead in retail (never read): write() has it.
	DATA_AT(0x00a5a694)
	int k_version = 1;
}

VA(0x00584310, 0x33)
t_battlefield_passablity_map::t_battlefield_passablity_map()
{
}

// Dead in retail (never called).
t_battlefield_passablity_map::t_battlefield_passablity_map(int size, int tile_height, t_screen_point const& view_size,
                                                           signed char const& value)
	: t_isometric_map<signed char>(size, tile_height, view_size, value)
{
}

VA(0x00584370, 0x8f)
t_battlefield_passablity_map::~t_battlefield_passablity_map()
{
}

// The rows follow each other from the last to the first, and nobody checks
// whether they are all there.
//
//     0         4      8             12      16       20
//     +---------+------+-------------+-------+--------+----------+----------------+-----
//     | version | size | tile height | width | height | last row | the one before | ...
//     +---------+------+-------------+-------+--------+----------+----------------+-----
//
// Width and height are those of the view. A cell has one byte, whose meaning stands at
// t_battlefield::set_preset_passability_maps.
VA(0x00584400, 0x170)
void t_battlefield_passablity_map::read(std::streambuf& stream, int version)
{
	int            map_version = ::get<int>(stream); // nobody looks at the version
	int            size = ::get<int>(stream);
	int            tile_height = ::get<int>(stream);
	t_screen_point view_size;

	stream >> view_size;
	initialize(size, tile_height, view_size, 0);

	t_map_point_2d point;

	point.row = get_size();
	while (point.row-- != 0)
	{
		point.column = get_row_start(point.row);

		int row_end = get_row_end(point.row);

		::read(stream, &get(point), row_end - point.column);
	}
}

// Dead in retail (never called).
void t_battlefield_passablity_map::write(std::streambuf& stream, t_progress_handler* handler)
{
	put(stream, k_version);
	put(stream, m_size);
	put(stream, m_tile_height);
	stream << m_view_size;

	t_map_point_2d point;

	point.row = get_size();
	while (point.row-- != 0)
	{
		point.column = get_row_start(point.row);

		int row_end = get_row_end(point.row);

		::write(stream, &get(point), row_end - point.column);
	}
}
