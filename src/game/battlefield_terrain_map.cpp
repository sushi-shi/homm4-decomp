#include "precompiled.h"
#include "battlefield_terrain_map.h"

#include <stdlib.h>

#include "battlefield_size.h"
#include "direction.h"
#include "enum_operators.h"
#include "isometric_map.h"
#include "map_point_2d_list.h"
#include "metatile_map.h"
#include "shared_ptr.h"
#include "streambuf_operators.h"
#include "transition_calculator.h"
#include "va.h"

static int const k_tile_height = 32;
static int const k_file_version = 0;
static int const k_tile_version = 4; // of t_abstract_tile
static int const k_river_height = 30;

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

	int get_row_end(int row) const
	{
		return m_tiles.get_row_end(row);
	}
	int get_row_start(int row) const
	{
		return m_tiles.get_row_start(row);
	}
	int get_size() const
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

	virtual void get_size(int& row_count, int& level_count) const;
	virtual void get_row_bounds(int row, int& start_column, int& stop_column) const;

	t_tile_map                   m_tiles;
	t_vertex_map                 m_vertices;
	t_shared_ptr<t_metatile_map> m_metatile_map;
}; // SIZE(t_impl, 0x68)

VA(0x00585620, 0x1b1)
t_battlefield_terrain_map::t_impl::t_impl()
	: m_tiles(internal_get_view_size(), k_tile_height, t_battlefield_terrain_tile()),
	  m_vertices(internal_get_view_size(), k_tile_height, t_battlefield_terrain_tile_vertex())
{
	m_metatile_map = new t_metatile_map(*this, rand());
}

VA(0x00585a90, 0x16)
void t_battlefield_terrain_map::t_impl::get_size(int& row_count, int& level_count) const
{
	row_count = m_tiles.get_size();
	level_count = 1;
}

VA(0x00585ab0, 0x2f)
void t_battlefield_terrain_map::t_impl::get_row_bounds(int row, int& start_column, int& stop_column) const
{
	assert(row >= 0 && row < m_tiles.get_size());
	start_column = m_tiles.get_row_start(row);
	stop_column = m_tiles.get_row_end(row);
}

VA(0x00585ae0, 0x12)
t_screen_point t_battlefield_terrain_map::get_view_size()
{
	return internal_get_view_size();
}

VA(0x00585b00, 0x71)
t_battlefield_terrain_map::t_battlefield_terrain_map()
	: m_impl(new t_impl)
{
}

// Dead in retail (never called).
t_battlefield_terrain_map::t_battlefield_terrain_map(t_battlefield_terrain_map const& other)
	: m_impl(new t_impl(*other.m_impl))
{
}

VA(0x00585ba0, 0xd9)
t_battlefield_terrain_map::~t_battlefield_terrain_map()
{
}

VA(0x00585c80, 0xd1)
void t_battlefield_terrain_map::establish_transitions()
{
	t_impl&                 impl = *m_impl;
	t_transition_calculator calculator;
	int                     size = impl.m_tiles.get_size();
	t_level_map_point_2d    point;

	for (point.row = 0; point.row < size; point.row++)
	{
		int start = impl.m_tiles.get_row_start(point.row);
		int stop = impl.m_tiles.get_row_end(point.row);

		for (point.column = start; point.column < stop; point.column++)
			calculator.set_transitions(impl, point);
	}
}

VA(0x00585d60, 0x7)
t_metatile_map const& t_battlefield_terrain_map::get_metatile_map() const
{
	return *m_impl->m_metatile_map;
}

VA(0x00585d70, 0x1c)
t_screen_point t_battlefield_terrain_map::get_screen_point(t_map_point_2d const& point) const
{
	return m_impl->m_tiles.get_screen_point(point);
}

VA(0x00585d90, 0x7)
int t_battlefield_terrain_map::get_size() const
{
	return m_impl->m_tiles.get_size();
}

int t_battlefield_terrain_map::get_vertex_size() const
{
	return m_impl->m_vertices.get_size();
}

VA(0x00585da0, 0x28)
t_battlefield_terrain_tile& t_battlefield_terrain_map::get_tile(t_map_point_2d const& point)
{
	return m_impl->m_tiles.get(t_level_map_point_2d(point, 0));
}

t_battlefield_terrain_tile const& t_battlefield_terrain_map::get_tile(t_map_point_2d const& point) const
{
	return m_impl->m_tiles.get(t_level_map_point_2d(point, 0));
}

VA(0x00585dd0, 0x17)
int t_battlefield_terrain_map::get_tile_row_end(int row) const
{
	return m_impl->m_tiles.get_row_end(row);
}

VA(0x00585df0, 0x17)
int t_battlefield_terrain_map::get_tile_row_start(int row) const
{
	return m_impl->m_tiles.get_row_start(row);
}

t_battlefield_terrain_tile_vertex& t_battlefield_terrain_map::get_tile_vertex(t_map_point_2d const& point)
{
	return m_impl->m_vertices.get(t_level_map_point_2d(point, 0));
}

VA(0x00585e10, 0x28)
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

VA(0x00585e40, 0x7c)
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

VA(0x00585ec0, 0x17)
int t_battlefield_terrain_map::get_tile_vertex_row_end(int row) const
{
	return m_impl->m_vertices.get_row_end(row);
}

VA(0x00585ee0, 0x17)
int t_battlefield_terrain_map::get_tile_vertex_row_start(int row) const
{
	return m_impl->m_vertices.get_row_start(row);
}

VA(0x00585f00, 0x3b)
bool t_battlefield_terrain_map::is_valid(t_map_point_2d const& point) const
{
	return m_impl->m_tiles.is_valid(point);
}

VA(0x00585f40, 0x117)
void t_battlefield_terrain_map::recalculate_vertex_lighting()
{
	t_impl&        impl = *m_impl;
	t_map_point_2d point;

	for (point.row = 0; point.row < impl.m_vertices.get_size(); point.row++)
	{
		int start = impl.m_vertices.get_row_start(point.row);
		int stop = impl.m_vertices.get_row_end(point.row);

		for (point.column = start; point.column < stop; point.column++)
		{
			t_battlefield_terrain_tile_vertex& vertex = impl.m_vertices.get(t_level_map_point_2d(point, 0));
			int                                light;

			if (point.column > start)
			{
				t_level_map_point_2d left_point(point.row, point.column - 1, 0);
				int                  left_height = impl.m_vertices.get(left_point).get_height();

				if (point.column < stop - 1)
				{
					int                  left_light = compute_edge_light(left_height, vertex.get_height());
					t_level_map_point_2d right_point(point.row, point.column + 1, 0);
					int                  right_height = impl.m_vertices.get(right_point).get_height();
					int                  right_light = compute_edge_light(vertex.get_height(), right_height);

					light = (left_light + right_light) / 2;
				}
				else
					light = compute_edge_light(left_height, vertex.get_height());
			}
			else
			{
				assert(point.column < stop - 1);

				t_level_map_point_2d right_point(point.row, point.column + 1, 0);
				int                  right_height = impl.m_vertices.get(right_point).get_height();

				light = compute_edge_light(vertex.get_height(), right_height);
			}
			vertex.set_light(light);
		}
	}
}

// Dead in retail (never called).
t_battlefield_terrain_map& t_battlefield_terrain_map::operator=(t_battlefield_terrain_map const& other)
{
	m_impl.reset(new t_impl(*other.m_impl));
	return *this;
}

VA(0x00586060, 0x26a)
void t_battlefield_terrain_map::reset_height(t_map_point_2d const& point, int height)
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

		int         current_height = get_tile_vertex(current).get_height();
		t_direction direction;

		points.pop_front();
		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			neighbor = current + get_direction_offset(direction);
			if (!is_valid(neighbor))
				continue;

			t_battlefield_terrain_tile_vertex& other = get_tile_vertex(neighbor);
			int                                other_height = other.get_height();
			int                                difference = other_height - current_height;
			int                                maximum;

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
VA(0x005862d0, 0x10b)
void t_battlefield_terrain_map::set_river_height()
{
	t_map_point_2d point;
	t_map_point_2d corner;
	t_map_point_2d offset;
	int            size = get_size();

	for (point.row = 0; point.row < size; point.row++)
	{
		int stop = get_tile_row_end(point.row);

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

VA(0x005863e0, 0x1aa)
bool t_battlefield_terrain_map::read(std::streambuf& stream)
{
	// Evidence: the debug build constructs three points here and in write, as
	// set_river_height does.
	t_map_point_2d point;
	t_map_point_2d corner; // Dead in retail (never used)
	t_map_point_2d offset; // Dead in retail (never used)
	int            size = get_size();
	int            version = get<short>(stream);
	int            tile_version = get<short>(stream);
	int            count;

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
			vertex->set_height(get<unsigned char>(stream));
			vertex++;
		}
	}
	recalculate_vertex_lighting();
	return true;
}

VA(0x00586590, 0x1af)
bool t_battlefield_terrain_map::write(std::streambuf& stream) const
{
	t_map_point_2d point;
	t_map_point_2d corner; // Dead in retail (never used)
	t_map_point_2d offset; // Dead in retail (never used)
	int            size = get_size();
	int            count;

	put<short>(stream, k_file_version);
	put<short>(stream, k_tile_version);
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
			put<unsigned char>(stream, vertex->get_height());
			vertex++;
		}
	}
	return true;
}
