#include "precompiled.h"
#include <stdlib.h>

#include "battlefield_size.h"
// Ours, not proven: the place of this line among the others.
#include "battlefield_terrain_map.h"
#include "direction.h"
#include "enum_operators.h"
#include "isometric_map.h"
#include "map_point_2d_list.h"
#include "metatile_map.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"
#include "transition_calculator.h"
#include "platform/random.h"

static i32 const k_tile_height = 32;
static i32 const k_file_version = 0;
static i32 const k_tile_version = 4; // of t_abstract_tile
static i32 const k_river_height = 30;

namespace
{

inline t_screen_point internal_get_view_size()
{
	return t_screen_point(k_battlefield_width, k_battlefield_height);
}

} // namespace

class t_battlefield_terrain_map::t_impl : public t_metatile_map::t_abstract_tile_map
{
public:
	typedef t_isometric_map<t_battlefield_terrain_tile>               t_tile_map;
	typedef t_isometric_vertex_map<t_battlefield_terrain_tile_vertex> t_vertex_map;

	t_impl();

	i32 get_row_end(i32 row) const
	{
		return m_tiles.get_row_end(row);
	}
	i32 get_row_start(i32 row) const
	{
		return m_tiles.get_row_start(row);
	}
	i32 get_size() const
	{
		return m_tiles.get_size();
	}
	t_battlefield_terrain_tile& get_tile(t_map_point_2d const& point)
	{
		return m_tiles.get(t_level_map_point_2d(point, 0));
	}
	t_battlefield_terrain_tile const& get_tile(t_map_point_2d const& point) const
	{
		return m_tiles.get(t_level_map_point_2d(point, 0));
	}
	t_screen_point get_view_size() const
	{
		return m_tiles.get_view_size();
	}
	bool is_valid(t_map_point_2d const& point) const
	{
		return m_tiles.is_valid(t_level_map_point_2d(point, 0));
	}

	virtual void get_size(i32& row_count, i32& level_count) const;
	virtual void get_row_bounds(i32 row, i32& start_column, i32& stop_column) const;

	t_tile_map                   m_tiles;
	t_vertex_map                 m_vertices;
	t_shared_ptr<t_metatile_map> m_metatile_map;
};

t_battlefield_terrain_map::t_impl::t_impl()
	: m_tiles(internal_get_view_size(), k_tile_height), m_vertices(internal_get_view_size(), k_tile_height)
{
	m_metatile_map = new t_metatile_map(*this, platform::msvc_rand());
}

void t_battlefield_terrain_map::t_impl::get_size(i32& row_count, i32& level_count) const
{
	row_count = m_tiles.get_size();
	level_count = 1;
}

void t_battlefield_terrain_map::t_impl::get_row_bounds(i32 row, i32& start_column, i32& stop_column) const
{
	assert(row >= 0 && row < m_tiles.get_size());
	start_column = m_tiles.get_row_start(row);
	stop_column = m_tiles.get_row_end(row);
}

t_screen_point t_battlefield_terrain_map::get_view_size()
{
	return internal_get_view_size();
}

t_battlefield_terrain_map::t_battlefield_terrain_map()
	: m_impl(new t_impl)
{
}

// Never called.
t_battlefield_terrain_map::t_battlefield_terrain_map(t_battlefield_terrain_map const& other)
	: m_impl(new t_impl(*other.m_impl))
{
}

t_battlefield_terrain_map::~t_battlefield_terrain_map()
{
}

void t_battlefield_terrain_map::establish_transitions()
{
	t_impl&                 impl = *m_impl;
	t_transition_calculator calculator;
	i32                     size = impl.m_tiles.get_size();
	t_level_map_point_2d    point;

	for (point.row = 0; point.row < size; point.row++)
	{
		i32 start = impl.m_tiles.get_row_start(point.row);
		i32 stop = impl.m_tiles.get_row_end(point.row);

		for (point.column = start; point.column < stop; point.column++)
			calculator.set_transitions(impl, point);
	}
}

t_metatile_map const& t_battlefield_terrain_map::get_metatile_map() const
{
	return *m_impl->m_metatile_map;
}

t_screen_point t_battlefield_terrain_map::get_screen_point(t_map_point_2d const& point) const
{
	return m_impl->m_tiles.get_screen_point(point);
}

i32 t_battlefield_terrain_map::get_size() const
{
	return m_impl->m_tiles.get_size();
}

i32 t_battlefield_terrain_map::get_vertex_size() const
{
	return m_impl->m_vertices.get_size();
}

t_battlefield_terrain_tile& t_battlefield_terrain_map::get_tile(t_map_point_2d const& point)
{
	return m_impl->m_tiles.get(t_level_map_point_2d(point, 0));
}

t_battlefield_terrain_tile const& t_battlefield_terrain_map::get_tile(t_map_point_2d const& point) const
{
	return m_impl->m_tiles.get(t_level_map_point_2d(point, 0));
}

i32 t_battlefield_terrain_map::get_tile_row_end(i32 row) const
{
	return m_impl->m_tiles.get_row_end(row);
}

i32 t_battlefield_terrain_map::get_tile_row_start(i32 row) const
{
	return m_impl->m_tiles.get_row_start(row);
}

t_battlefield_terrain_tile_vertex& t_battlefield_terrain_map::get_tile_vertex(t_map_point_2d const& point)
{
	return m_impl->m_vertices.get(t_level_map_point_2d(point, 0));
}

t_battlefield_terrain_tile_vertex const& t_battlefield_terrain_map::get_tile_vertex(t_map_point_2d const& point) const
{
	return m_impl->m_vertices.get(t_level_map_point_2d(point, 0));
}

t_quad<t_battlefield_terrain_tile_vertex&> t_battlefield_terrain_map::get_tile_vertex_quad(t_map_point_2d const& point)
{
	t_impl&                            impl = *m_impl;
	t_level_map_point_2d               vertex_point(point, 0);
	t_battlefield_terrain_tile_vertex& top = impl.m_vertices.get(vertex_point);

	vertex_point.row++;

	t_battlefield_terrain_tile_vertex& left = impl.m_vertices.get(vertex_point);

	vertex_point.column++;

	t_battlefield_terrain_tile_vertex& bottom = impl.m_vertices.get(vertex_point);

	vertex_point.row--;

	t_battlefield_terrain_tile_vertex& right = impl.m_vertices.get(vertex_point);

	return t_quad<t_battlefield_terrain_tile_vertex&>(left, top, right, bottom);
}

t_quad<t_battlefield_terrain_tile_vertex const&> t_battlefield_terrain_map::get_tile_vertex_quad(t_map_point_2d const& point) const
{
	t_impl const&                            impl = *m_impl;
	t_level_map_point_2d                     vertex_point(point, 0);
	t_battlefield_terrain_tile_vertex const& top = impl.m_vertices.get(vertex_point);

	vertex_point.row++;

	t_battlefield_terrain_tile_vertex const& left = impl.m_vertices.get(vertex_point);

	vertex_point.column++;

	t_battlefield_terrain_tile_vertex const& bottom = impl.m_vertices.get(vertex_point);

	vertex_point.row--;

	t_battlefield_terrain_tile_vertex const& right = impl.m_vertices.get(vertex_point);

	return t_quad<t_battlefield_terrain_tile_vertex const&>(left, top, right, bottom);
}

i32 t_battlefield_terrain_map::get_tile_vertex_row_end(i32 row) const
{
	return m_impl->m_vertices.get_row_end(row);
}

i32 t_battlefield_terrain_map::get_tile_vertex_row_start(i32 row) const
{
	return m_impl->m_vertices.get_row_start(row);
}

bool t_battlefield_terrain_map::is_valid(t_map_point_2d const& point) const
{
	return m_impl->m_tiles.is_valid(point);
}

void t_battlefield_terrain_map::recalculate_vertex_lighting()
{
	t_impl&        impl = *m_impl;
	t_map_point_2d point;

	for (point.row = 0; point.row < impl.m_vertices.get_size(); point.row++)
	{
		i32 start = impl.m_vertices.get_row_start(point.row);
		i32 stop = impl.m_vertices.get_row_end(point.row);

		for (point.column = start; point.column < stop; point.column++)
		{
			t_battlefield_terrain_tile_vertex& vertex = impl.m_vertices.get(t_level_map_point_2d(point, 0));
			i32                                light;

			if (point.column > start)
			{
				t_level_map_point_2d left_point(point.row, point.column - 1, 0);
				i32                  left_height = impl.m_vertices.get(left_point).get_height();

				if (point.column < stop - 1)
				{
					i32                  left_light = compute_edge_light(left_height, vertex.get_height());
					t_level_map_point_2d right_point(point.row, point.column + 1, 0);
					i32                  right_height = impl.m_vertices.get(right_point).get_height();
					i32                  right_light = compute_edge_light(vertex.get_height(), right_height);

					light = (left_light + right_light) / 2;
				}
				else
					light = compute_edge_light(left_height, vertex.get_height());
			}
			else
			{
				assert(point.column < stop - 1);

				t_level_map_point_2d right_point(point.row, point.column + 1, 0);
				i32                  right_height = impl.m_vertices.get(right_point).get_height();

				light = compute_edge_light(vertex.get_height(), right_height);
			}
			vertex.set_light(light);
		}
	}
}

// Never called.
t_battlefield_terrain_map& t_battlefield_terrain_map::operator=(t_battlefield_terrain_map const& other)
{
	m_impl.reset(new t_impl(*other.m_impl));
	return *this;
}

void t_battlefield_terrain_map::reset_height(t_map_point_2d const& point, i32 height)
{
	t_map_point_2d_list                points;
	t_map_point_2d                     neighbor;
	t_map_point_2d                     current;
	t_battlefield_terrain_tile_vertex& vertex = get_tile_vertex(point);

	if (vertex.get_height() == height)
		return;
	vertex.set_height(height);
	points.push_back(point);
	while (!points.empty())
	{
		current = points.front();

		i32         current_height = get_tile_vertex(current).get_height();
		t_direction direction;

		points.pop_front();
		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			neighbor = current + get_direction_offset(direction);
			if (!is_valid(neighbor))
				continue;

			t_battlefield_terrain_tile_vertex& other = get_tile_vertex(neighbor);
			i32                                other_height = other.get_height();
			i32                                difference = other_height - current_height;
			i32                                maximum;

			// The cells east, south, west and north of a cell on the screen touch it only at a
			// corner: they are farther away.
			if (direction & 1)
				maximum = 24;
			else
				maximum = 16;

			if (abs(difference) <= maximum)
				continue;
			if (difference < 0)
				other.set_height(current_height - maximum);
			else
				other.set_height(current_height + maximum);
			points.push_back(neighbor);
		}
	}
}

// is_valid asks for a tile and not for a corner, so the corners at the right and lower edge of the
// map keep their height.
void t_battlefield_terrain_map::set_river_height()
{
	t_map_point_2d point;
	t_map_point_2d corner;
	t_map_point_2d offset;
	i32            size = get_size();

	for (point.row = 0; point.row < size; point.row++)
	{
		i32 stop = get_tile_row_end(point.row);

		for (point.column = get_tile_row_start(point.row); point.column < stop; point.column++)
		{
			t_terrain_type terrain = get_tile(point).get_terrain();

			if (terrain != k_terrain_river && terrain != k_terrain_ice)
				continue;
			for (offset.row = 0; offset.row <= 1; offset.row++)
			{
				for (offset.column = 0; offset.column <= 1; offset.column++)
				{
					corner = point + offset;
					if (is_valid(corner))
						reset_height(corner, k_river_height);
				}
			}
		}
	}
}

bool t_battlefield_terrain_map::read(std::streambuf& stream)
{
	t_map_point_2d point;
	t_map_point_2d corner; // Unused
	t_map_point_2d offset; // Unused
	i32            size = get_size();
	i32            version = get<i16>(stream);
	i32            tile_version = get<i16>(stream);
	i32            count;

	if (version < 0 || version > k_file_version)
		return false;
	for (point.row = 0; point.row < size; point.row++)
	{
		point.column = get_tile_row_start(point.row);
		count = get_tile_row_end(point.row) - point.column;

		t_battlefield_terrain_tile* tile = &get_tile(point);

		while (count--)
		{
			if (!tile->read(stream, tile_version))
				return false;
			tile++;
		}
	}
	size = get_vertex_size();
	for (point.row = 0; point.row < size; point.row++)
	{
		point.column = get_tile_vertex_row_start(point.row);
		count = get_tile_vertex_row_end(point.row) - point.column;

		t_battlefield_terrain_tile_vertex* vertex = &get_tile_vertex(point);

		while (count--)
		{
			vertex->set_height(get<u8>(stream));
			vertex++;
		}
	}
	recalculate_vertex_lighting();
	return true;
}

bool t_battlefield_terrain_map::write(std::streambuf& stream) const
{
	t_map_point_2d point;
	t_map_point_2d corner; // Unused
	t_map_point_2d offset; // Unused
	i32            size = get_size();
	i32            count;

	put<i16>(stream, k_file_version);
	put<i16>(stream, k_tile_version);
	for (point.row = 0; point.row < size; point.row++)
	{
		point.column = get_tile_row_start(point.row);
		count = get_tile_row_end(point.row) - point.column;

		t_battlefield_terrain_tile const* tile = &get_tile(point);

		while (count--)
		{
			if (!tile->write(stream))
				return false;
			tile++;
		}
	}
	size = get_vertex_size();
	for (point.row = 0; point.row < size; point.row++)
	{
		point.column = get_tile_vertex_row_start(point.row);
		count = get_tile_vertex_row_end(point.row) - point.column;

		t_battlefield_terrain_tile_vertex const* vertex = &get_tile_vertex(point);

		while (count--)
		{
			put<u8>(stream, vertex->get_height());
			vertex++;
		}
	}
	return true;
}
