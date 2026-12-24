// A map of values for the tiles of the adventure map, or for the cells of a battlefield, whose rows
// run diagonally: a row starts on the upper left of the screen and ends on its lower right. A map has
// only the cells that can be seen in its view, so its rows differ in length.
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
	int            y = point.y * 2 - view_size.y;
	int            tile_width = tile_height * 2;
	int            center = map_size * tile_width;

	result.column = (center + y * 2 + x + 1) / (tile_height * 4);
	result.row = (center - x + y * 2 + 2) / (tile_height * 4);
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

template <class t_base, class t_type>
class t_basic_isometric_map : public t_base
{
public:
	t_type& get(t_map_point_2d const& point)
	{
		assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
		assert(m_levels == 1);
		return m_values[point.column + get_row_offset(point.row)];
	}
	t_type const& get(t_map_point_2d const& point) const
	{
		assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
		assert(m_levels == 1);
		return m_values[point.column + get_row_offset(point.row)];
	}
	t_type& get(t_level_map_point_2d const& point)
	{
		assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
		assert(point.level >= 0 && point.level < m_levels);
		return m_values[point.column + get_row_offset(point.row) + point.level * m_cell_count];
	}
	t_type const& get(t_level_map_point_2d const& point) const
	{
		assert(point.row >= 0 && point.row < get_size() && point.column >= get_row_start( point.row ) && point.column < get_row_end( point.row ));
		assert(point.level >= 0 && point.level < m_levels);
		return m_values[point.column + get_row_offset(point.row) + point.level * m_cell_count];
	}
	int get_levels() const
	{
		return m_levels;
	}
	bool is_valid(t_map_point_2d const& point) const
	{
		return t_base::is_valid(point);
	}
	bool is_valid(t_level_map_point_2d const& point) const
	{
		return point.level >= 0 && point.level < m_levels && t_base::is_valid(point);
	}

	void initialize(int size, int tile_height, int levels, t_type const& value)
	{
		m_levels = levels;
		t_base::initialize(size, tile_height);
		m_values.resize(m_cell_count * m_levels, value);
	}
	void initialize(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
	{
		m_levels = 1;
		t_base::initialize(size, tile_height, view_size);
		m_values.resize(m_cell_count, value);
	}
	void initialize(t_screen_point const& view_size, int tile_height, t_type const& value)
	{
		m_levels = 1;
		t_base::initialize(view_size, tile_height);
		m_values.resize(m_cell_count, value);
	}

protected:
	t_basic_isometric_map()
		: m_levels(0)
	{
	}
	t_basic_isometric_map(int size, int tile_height, int levels, t_type const& value)
	{
		initialize(size, tile_height, levels, value);
	}
	t_basic_isometric_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
	{
		initialize(size, tile_height, view_size, value);
	}
	t_basic_isometric_map(t_screen_point const& view_size, int tile_height, t_type const& value)
	{
		initialize(view_size, tile_height, value);
	}
	~t_basic_isometric_map()
	{
	}

	int                 m_levels;
	std::vector<t_type> m_values;
};

template <class t_type>
class t_isometric_map : public t_basic_isometric_map<t_isometric_tile_map_base, t_type>
{
	typedef t_basic_isometric_map<t_isometric_tile_map_base, t_type> t_base;

public:
	t_isometric_map()
	{
	}
	t_isometric_map(int size, int tile_height, int levels, t_type const& value)
		: t_base(size, tile_height, levels, value)
	{
	}
	t_isometric_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
		: t_base(size, tile_height, view_size, value)
	{
	}
	t_isometric_map(t_screen_point const& view_size, int tile_height, t_type const& value)
		: t_base(view_size, tile_height, value)
	{
	}
};

template <class t_type>
class t_isometric_vertex_map : public t_basic_isometric_map<t_isometric_vertex_map_base, t_type>
{
	typedef t_basic_isometric_map<t_isometric_vertex_map_base, t_type> t_base;

public:
	t_isometric_vertex_map()
	{
	}
	t_isometric_vertex_map(int size, int tile_height, int levels, t_type const& value)
		: t_base(size, tile_height, levels, value)
	{
	}
	t_isometric_vertex_map(int size, int tile_height, t_screen_point const& view_size, t_type const& value)
		: t_base(size, tile_height, view_size, value)
	{
	}
	t_isometric_vertex_map(t_screen_point const& view_size, int tile_height, t_type const& value)
		: t_base(view_size, tile_height, value)
	{
	}
};

#endif
