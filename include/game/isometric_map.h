// A map of values for the tiles of the adventure map, or for the cells of a battlefield, whose rows
// run diagonally: a row starts on the upper left of the screen and ends on its lower right. A map
// has only the cells that can be seen in its view, so its rows differ in length.
#ifndef ISOMETRIC_MAP_H
#define ISOMETRIC_MAP_H

#include <assert.h>
#include <vector>

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "bool_vector.h"
#include "copy_on_write_ptr.h"
#include "map_point_2d.h"
#include "screen_point.h"

// The center of a view shows the center of the map.
inline t_map_point_2d convert_screen_point_to_map(t_screen_point point, i32 tile_height, t_screen_point view_size,
                                                  i32 map_size)
{
	t_map_point_2d result;
	i32            x = point.x * 2 - view_size.x;
	i32            y = point.y * 4 - view_size.y * 2;
	i32            tile_width = tile_height * 2;
	i32            center = map_size * tile_width;

	result.column = (center + y + x + 1) / (tile_width * 2);
	result.row = (center - x + y + 2) / (tile_width * 2);
	return result;
}

inline t_screen_point convert_map_point_to_screen(t_map_point_2d const& point, i32 tile_height, t_screen_point view_size,
                                                  i32 map_size)
{
	t_screen_point result;
	i32            tile_width = tile_height * 2;

	result.x = (view_size.x + (point.column - point.row) * tile_width) / 2;
	result.y = (view_size.y + (point.row - map_size + point.column) * tile_height) / 2;
	return result;
}

struct t_isometric_map_row_data
{
	i32 offset; // of the cell with column 0, which may lie in front of the row
	i32 start;
	i32 end;
};

struct t_isometric_map_base_base
{
public:
	t_map_point_2d get_map_point(t_screen_point const& point) const;
	t_screen_point get_screen_point(t_map_point_2d const& point) const;

	i32 get_row_end(i32 row) const
	{
		assert(row >= 0 && row < m_size);
		return (*m_rows)[row].end;
	}
	i32 get_row_size(i32 row) const
	{
		assert(row >= 0 && row < m_size);
		return get_row_end(row) - get_row_start(row);
	}
	i32 get_row_start(i32 row) const
	{
		assert(row >= 0 && row < m_size);
		return (*m_rows)[row].start;
	}
	i32 get_size() const
	{
		return m_size;
	}
	// Never called.
	i32 get_tile_height() const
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

	void base_initialize(i32 size, i32 tile_height, t_screen_point const& view_size);
	i32  get_row_offset(i32 row) const
	{
		assert(row >= 0 && row < m_size);
		return (*m_rows)[row].offset;
	}

	i32                                                         m_size;
	i32                                                         m_tile_height;
	i32                                                         m_cell_count;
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

	void initialize(i32 size, i32 tile_height);
	void initialize(t_screen_point const& view_size, i32 tile_height);
	void initialize(i32 size, i32 tile_height, t_screen_point const& view_size)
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

	void initialize(i32 size, i32 tile_height);
	void initialize(t_screen_point const& view_size, i32 tile_height);
	void initialize(i32 size, i32 tile_height, t_screen_point const& view_size);
};

template <class t_base, class t_type>
class t_basic_isometric_map : public t_base
{
public:
	t_type&       get(t_map_point_2d const& point);
	t_type const& get(t_map_point_2d const& point) const;
	t_type&       get(t_level_map_point_2d const& point);
	t_type const& get(t_level_map_point_2d const& point) const;
	i32           get_levels() const;
	void          initialize(i32 size, i32 levels, i32 tile_height, t_type const& value);
	void          initialize(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value);
	void          initialize(t_screen_point const& view_size, i32 tile_height, t_type const& value);
	bool          is_valid(t_map_point_2d const& point) const;
	bool          is_valid(t_level_map_point_2d const& point) const;
	void          set_levels(i32 levels, t_type const& value = t_type());

protected:
	t_basic_isometric_map(i32 size, i32 levels, i32 tile_height, t_type const& value);
	t_basic_isometric_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value);
	t_basic_isometric_map(t_screen_point const& view_size, i32 tile_height, t_type const& value);
	t_basic_isometric_map();
	~t_basic_isometric_map()
	{
	}

	i32                 m_levels;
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
	typename t_vector_with_addresses<t_type>::t_vector m_values;
};

template <class t_base, class t_type>
t_type& t_basic_isometric_map<t_base, t_type>::get(t_map_point_2d const& point)
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(m_levels == 1);
	return m_values[point.column + this->get_row_offset(point.row)];
}

template <class t_base, class t_type>
t_type const& t_basic_isometric_map<t_base, t_type>::get(t_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(m_levels == 1);
	return m_values[point.column + this->get_row_offset(point.row)];
}

template <class t_base, class t_type>
t_type& t_basic_isometric_map<t_base, t_type>::get(t_level_map_point_2d const& point)
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(point.level >= 0 && point.level < m_levels);
	return m_values[point.column + this->get_row_offset(point.row) + point.level * this->m_cell_count];
}

template <class t_base, class t_type>
t_type const& t_basic_isometric_map<t_base, t_type>::get(t_level_map_point_2d const& point) const
{
	assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
	assert(point.level >= 0 && point.level < m_levels);
	return m_values[point.column + this->get_row_offset(point.row) + point.level * this->m_cell_count];
}

template <class t_base, class t_type>
i32 t_basic_isometric_map<t_base, t_type>::get_levels() const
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
void t_basic_isometric_map<t_base, t_type>::initialize(i32 size, i32 levels, i32 tile_height, t_type const& value)
{
	m_levels = levels;
	t_base::initialize(size, tile_height);
	m_values.resize(this->m_cell_count * levels, value);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::initialize(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value)
{
	m_levels = 1;
	t_base::initialize(size, tile_height, view_size);
	m_values.resize(this->m_cell_count, value);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::initialize(t_screen_point const& view_size, i32 tile_height, t_type const& value)
{
	m_levels = 1;
	t_base::initialize(view_size, tile_height);
	m_values.resize(this->m_cell_count, value);
}

template <class t_base, class t_type>
void t_basic_isometric_map<t_base, t_type>::set_levels(i32 levels, t_type const& value)
{
	m_levels = levels;
	m_values.resize(this->m_cell_count * levels, value);
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map()
	: m_levels(0)
{
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map(i32 size, i32 levels, i32 tile_height, t_type const& value)
{
	initialize(size, levels, tile_height, value);
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value)
{
	initialize(size, tile_height, view_size, value);
}

template <class t_base, class t_type>
t_basic_isometric_map<t_base, t_type>::t_basic_isometric_map(t_screen_point const& view_size, i32 tile_height, t_type const& value)
{
	initialize(view_size, tile_height, value);
}

template <class t_type>
class t_isometric_map : public t_basic_isometric_map<t_isometric_tile_map_base, t_type>
{
	typedef t_basic_isometric_map<t_isometric_tile_map_base, t_type> t_base;

public:
	t_isometric_map(i32 size, i32 levels, i32 tile_height, t_type const& value);
	t_isometric_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value);
	t_isometric_map()
	{
	}
	t_isometric_map(t_screen_point const& view_size, i32 tile_height, t_type const& value = t_type());
};

template <class t_type>
t_isometric_map<t_type>::t_isometric_map(i32 size, i32 levels, i32 tile_height, t_type const& value)
	: t_base(size, levels, tile_height, value)
{
}

template <class t_type>
t_isometric_map<t_type>::t_isometric_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value)
	: t_base(size, tile_height, view_size, value)
{
}

template <class t_type>
t_isometric_map<t_type>::t_isometric_map(t_screen_point const& view_size, i32 tile_height, t_type const& value)
	: t_base(view_size, tile_height, value)
{
}

template <class t_type>
class t_isometric_vertex_map : public t_basic_isometric_map<t_isometric_vertex_map_base, t_type>
{
	typedef t_basic_isometric_map<t_isometric_vertex_map_base, t_type> t_base;

public:
	t_isometric_vertex_map(i32 size, i32 levels, i32 tile_height, t_type const& value);
	t_isometric_vertex_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value);
	t_isometric_vertex_map()
	{
	}
	t_isometric_vertex_map(t_screen_point const& view_size, i32 tile_height, t_type const& value = t_type());
};

template <class t_type>
t_isometric_vertex_map<t_type>::t_isometric_vertex_map(i32 size, i32 levels, i32 tile_height, t_type const& value)
	: t_base(size, levels, tile_height, value)
{
}

template <class t_type>
t_isometric_vertex_map<t_type>::t_isometric_vertex_map(i32 size, i32 tile_height, t_screen_point const& view_size, t_type const& value)
	: t_base(size, tile_height, view_size, value)
{
}

template <class t_type>
t_isometric_vertex_map<t_type>::t_isometric_vertex_map(t_screen_point const& view_size, i32 tile_height, t_type const& value)
	: t_base(view_size, tile_height, value)
{
}

#endif
