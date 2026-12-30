// A map of values for the tiles of the adventure map, or for the cells of a battlefield, whose rows
// run diagonally: a row starts on the upper left of the screen and ends on its lower right. A map
// has only the cells that can be seen in its view, so its rows differ in length.
//
// Evidence: the debug map has the names of the classes and functions, and the texts of the asserts.
// The names m_cell_count, m_tile_height, m_view_size, m_rows and m_values are ours.
#ifndef ISOMETRIC_MAP_H
#define ISOMETRIC_MAP_H

#include <assert.h>
#include <vector>

#include "adv_map_point.h"
#include "copy_on_write_ptr.h"
#include "map_point_2d.h"
#include "screen_point.h"

// The center of a view shows the center of the map.
inline t_map_point_2d convert_screen_point_to_map(t_screen_point point, int tile_height, t_screen_point view_size,
                                                  int map_size)
{
	t_map_point_2d result;
	int            x = point.x * 2 - view_size.x;
	int            y = point.y * 4 - view_size.y * 2;
	int            tile_width = tile_height * 2;
	int            center = map_size * tile_width;

	result.column = (center + y + x + 1) / (tile_width * 2);
	result.row = (center - x + y + 2) / (tile_width * 2);
	return result;
}

inline t_screen_point convert_map_point_to_screen(t_map_point_2d const& point, int tile_height, t_screen_point view_size,
                                                  int map_size)
{
	t_screen_point result;
	int            tile_width = tile_height * 2;

	result.x = (view_size.x + (point.column - point.row) * tile_width) / 2;
	result.y = (view_size.y + (point.row - map_size + point.column) * tile_height) / 2;
	return result;
}

struct t_isometric_map_row_data
{
	int offset; // of the cell with column 0, which may lie in front of the row
	int start;
	int end;
};

struct t_isometric_map_base_base
{
public:
	t_map_point_2d get_map_point(t_screen_point const& point) const;
	t_screen_point get_screen_point(t_map_point_2d const& point) const;

	int get_row_end(int row) const
	{
		assert(row >= 0 && row < m_size);
		return (*m_rows)[row].end;
	}
	int get_row_size(int row) const
	{
		assert(row >= 0 && row < m_size);
		return get_row_end(row) - get_row_start(row);
	}
	int get_row_start(int row) const
	{
		assert(row >= 0 && row < m_size);
		return (*m_rows)[row].start;
	}
	int get_size() const
	{
		return m_size;
	}
	// Dead in retail (never called).
	int get_tile_height() const
	{
		return m_tile_height;
	}
	t_screen_point get_view_size() const
	{
		return m_view_size;
	}
	bool is_valid(t_map_point_2d const& point) const
	{
		if (point.row < 0 || point.row >= m_size)
			return false;
		return point.column >= get_row_start(point.row) && point.column < get_row_end(point.row);
	}

protected:
	t_isometric_map_base_base();
	~t_isometric_map_base_base()
	{
	}

	void base_initialize(int size, int tile_height, t_screen_point const& view_size);
	int  get_row_offset(int row) const
	{
		assert(row >= 0 && row < m_size);
		return (*m_rows)[row].offset;
	}

	int                                                         m_size;
	int                                                         m_tile_height;
	int                                                         m_cell_count;
	t_screen_point                                              m_view_size;
	t_copy_on_write_ptr<std::vector<t_isometric_map_row_data> > m_rows;
};

// Has a value for each tile.
class t_isometric_tile_map_base : public t_isometric_map_base_base
{
protected:
	t_isometric_tile_map_base()
	{
	}
	~t_isometric_tile_map_base()
	{
	}

	void initialize(int size, int tile_height);
	void initialize(t_screen_point const& view_size, int tile_height);
	void initialize(int size, int tile_height, t_screen_point const& view_size)
	{
		base_initialize(size, tile_height, view_size);
	}
};

// Has a value for each corner of the tiles.
class t_isometric_vertex_map_base : public t_isometric_map_base_base
{
protected:
	t_isometric_vertex_map_base()
	{
	}
	~t_isometric_vertex_map_base()
	{
	}

	void initialize(int size, int tile_height);
	void initialize(t_screen_point const& view_size, int tile_height);
	void initialize(int size, int tile_height, t_screen_point const& view_size);
};

// Evidence: only the destructor is defined in the class. The executable has it among the
// destructors of the maps, in front of what it calls, and so it has an exception frame that it does
// not need; the other members come behind.
template <class t_base, class t_type>
class t_basic_isometric_map : public t_base
{
public:
	t_type&       get(t_map_point_2d const& point);
	t_type const& get(t_map_point_2d const& point) const;
	t_type&       get(t_level_map_point_2d const& point);
	t_type const& get(t_level_map_point_2d const& point) const;
	int           get_levels() const;
	void          initialize(int size, int levels, int tile_height, t_type const& value);
	void          initialize(int size, int tile_height, t_screen_point const& view_size, t_type const& value);
	void          initialize(t_screen_point const& view_size, int tile_height, t_type const& value);
	bool          is_valid(t_map_point_2d const& point) const;
	bool          is_valid(t_level_map_point_2d const& point) const;
	void          set_levels(int levels, t_type const& value = t_type());

protected:
	t_basic_isometric_map(int size, int levels, int tile_height, t_type const& value);
	t_basic_isometric_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value);
	t_basic_isometric_map(t_screen_point const& view_size, int tile_height, t_type const& value);
	t_basic_isometric_map();
	~t_basic_isometric_map()
	{
	}

	int                 m_levels;
	// Row after row without the cells that the view does not show, and the levels one behind the
	// other, m_cell_count values each. A cell stands at column + offset + level * m_cell_count,
	// with the numbers that t_isometric_map_row_data has for its row. A map of six tiles on a side
	// has 24 cells:
	//
	//     column   0  1  2  3  4  5     start  end  offset
	//     row 0    .  .  0  1  .  .       2     4     -2
	//         1    .  2  3  4  5  .       1     5      1
	//         2    6  7  8  9 10 11       0     6      6
	//         3   12 13 14 15 16 17       0     6     12
	//         4    . 18 19 20 21  .       1     5     17
	//         5    .  . 22 23  .  .       2     4     20
	//
	// Such a map stands on its corner on the screen, and the view is a rectangle whose sides cut
	// off the four corners.
	std::vector<t_type> m_values;
};

template <class t_base, class t_type>
t_type& t_basic_isometric_map<t_base, t_type>::get(t_map_point_2d const& point)
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(m_levels == 1);
	return m_values[point.column + get_row_offset(point.row)];
}

template <class t_base, class t_type>
t_type const& t_basic_isometric_map<t_base, t_type>::get(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(m_levels == 1);
	return m_values[point.column + get_row_offset(point.row)];
}

template <class t_base, class t_type>
t_type& t_basic_isometric_map<t_base, t_type>::get(t_level_map_point_2d const& point)
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(point.level >= 0 && point.level < m_levels);
	return m_values[point.column + get_row_offset(point.row) + point.level * m_cell_count];
}

template <class t_base, class t_type>
t_type const& t_basic_isometric_map<t_base, t_type>::get(t_level_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(point.level >= 0 && point.level < m_levels);
	return m_values[point.column + get_row_offset(point.row) + point.level * m_cell_count];
}

template <class t_base, class t_type>
int t_basic_isometric_map<t_base, t_type>::get_levels() const
{
	return m_levels;
}

template <class t_base, class t_type>
bool t_basic_isometric_map<t_base, t_type>::is_valid(t_map_point_2d const& point) const
{
	return t_base::is_valid(point);
}

template <class t_base, class t_type>
bool t_basic_isometric_map<t_base, t_type>::is_valid(t_level_map_point_2d const& point) const
{
	return point.level >= 0 && point.level < m_levels && t_base::is_valid(point);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::initialize(int size, int levels, int tile_height, t_type const& value)
{
	m_levels = levels;
	t_base::initialize(size, tile_height);
	m_values.resize(m_cell_count * levels, value);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::initialize(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
{
	m_levels = 1;
	t_base::initialize(size, tile_height, view_size);
	m_values.resize(m_cell_count, value);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::initialize(t_screen_point const& view_size, int tile_height, t_type const& value)
{
	m_levels = 1;
	t_base::initialize(view_size, tile_height);
	m_values.resize(m_cell_count, value);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::set_levels(int levels, t_type const& value)
{
	m_levels = levels;
	m_values.resize(m_cell_count * levels, value);
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map()
	: m_levels(0)
{
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map(int size, int levels, int tile_height, t_type const& value)
{
	initialize(size, levels, tile_height, value);
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
{
	initialize(size, tile_height, view_size, value);
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map(t_screen_point const& view_size, int tile_height, t_type const& value)
{
	initialize(view_size, tile_height, value);
}

// Evidence: in ai_combat_data_cache the default constructor stands in the order of the classes,
// in Complete (0x00517100, of the base) and in the debug build. So it has its body in the
// class, the others do not. The constructor from a view size has a default for its value, here and
// in the map of vertices: in the debug build of battlefield_terrain_map the functions that the
// compiler makes for the tile and the vertex stand where the constructor of its t_impl needs
// them, which a default argument gives and a temporary written there does not.
template <class t_type>
class t_isometric_map : public t_basic_isometric_map<t_isometric_tile_map_base, t_type>
{
	typedef t_basic_isometric_map<t_isometric_tile_map_base, t_type> t_base;

public:
	t_isometric_map(int size, int levels, int tile_height, t_type const& value);
	t_isometric_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value);
	t_isometric_map()
	{
	}
	t_isometric_map(t_screen_point const& view_size, int tile_height, t_type const& value = t_type());
};

template <class t_type>
t_isometric_map<t_type>::t_isometric_map(int size, int levels, int tile_height, t_type const& value)
	: t_base(size, levels, tile_height, value)
{
}

template <class t_type>
t_isometric_map<t_type>::t_isometric_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
	: t_base(size, tile_height, view_size, value)
{
}

template <class t_type>
t_isometric_map<t_type>::t_isometric_map(t_screen_point const& view_size, int tile_height, t_type const& value)
	: t_base(view_size, tile_height, value)
{
}

template <class t_type>
class t_isometric_vertex_map : public t_basic_isometric_map<t_isometric_vertex_map_base, t_type>
{
	typedef t_basic_isometric_map<t_isometric_vertex_map_base, t_type> t_base;

public:
	t_isometric_vertex_map(int size, int levels, int tile_height, t_type const& value);
	t_isometric_vertex_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value);
	t_isometric_vertex_map()
	{
	}
	t_isometric_vertex_map(t_screen_point const& view_size, int tile_height, t_type const& value = t_type());
};

template <class t_type>
t_isometric_vertex_map<t_type>::t_isometric_vertex_map(int size, int levels, int tile_height, t_type const& value)
	: t_base(size, levels, tile_height, value)
{
}

template <class t_type>
t_isometric_vertex_map<t_type>::t_isometric_vertex_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
	: t_base(size, tile_height, view_size, value)
{
}

template <class t_type>
t_isometric_vertex_map<t_type>::t_isometric_vertex_map(t_screen_point const& view_size, int tile_height, t_type const& value)
	: t_base(view_size, tile_height, value)
{
}

#endif
