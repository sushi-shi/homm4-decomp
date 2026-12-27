#include "precompiled.h"

#include "isometric_map.h"

t_isometric_map_base_base::t_isometric_map_base_base()
	: m_size(0), m_tile_height(0), m_view_size(0, 0)
{
}

// Never called.
t_map_point_2d t_isometric_map_base_base::get_map_point(t_screen_point const& point) const
{
	return convert_screen_point_to_map(point, m_tile_height, m_view_size, m_size);
}

t_screen_point t_isometric_map_base_base::get_screen_point(t_map_point_2d const& point) const
{
	return convert_map_point_to_screen(point, m_tile_height, m_view_size, m_size);
}

void t_isometric_map_base_base::base_initialize(i32 size, i32 tile_height, t_screen_point const& view_size)
{
	m_size = size;
	m_tile_height = tile_height;
	m_view_size = view_size;
	m_cell_count = 0;

	i32 tile_width = tile_height * 2;
	i32 map_height = m_size * tile_height;
	i32 top = (map_height - m_view_size.y) / 2;
	i32 map_width = m_size * tile_width;
	i32 left = (map_width - m_view_size.x) / 2 - map_width / 2;
	i32 right = m_view_size.x + left;
	i32 bottom = m_view_size.y + top;
	i32 first_start = top * 2 / tile_height - 1;
	i32 last_end = (bottom * 2 + tile_height - 1) / tile_height;
	i32 second_start = (left * 2 + 1 - tile_width) / tile_width;
	i32 second_end = (right * 2 + tile_width - 1) / tile_width + 1;

	m_rows->resize(m_size);
	for (i32 i = 0; i < m_size; i++)
	{
		t_isometric_map_row_data& row = (*m_rows)[i];

		if (first_start - i >= 0)
			row.start = first_start - i;
		else if (second_start + i >= 0)
			row.start = second_start + i;
		else
			row.start = 0;
		if (second_end + i <= m_size)
			row.end = second_end + i;
		else if (last_end - i <= m_size)
			row.end = last_end - i;
		else
			row.end = m_size;
		assert(row.start <= row.end);
		row.offset = m_cell_count - row.start;
		m_cell_count += row.end - row.start;
	}
}

void t_isometric_tile_map_base::initialize(i32 size, i32 tile_height)
{
	i32 tile_width = tile_height * 2;

	m_view_size.x = size * tile_width / 2;
	m_view_size.y = size * tile_height / 2;
	base_initialize(size, tile_height, m_view_size);
}

void t_isometric_tile_map_base::initialize(t_screen_point const& view_size, i32 tile_height)
{
	i32 tile_width = tile_height * 2;
	i32 size = (view_size.y * 2 + view_size.x + tile_width - 1) / tile_width;

	base_initialize(size, tile_height, view_size);
}

void t_isometric_vertex_map_base::initialize(i32 size, i32 tile_height)
{
	i32 tile_width = tile_height * 2;

	m_view_size.x = size * tile_width / 2;
	m_view_size.y = size * tile_height / 2;
	initialize(size, tile_height, m_view_size);
}

void t_isometric_vertex_map_base::initialize(t_screen_point const& view_size, i32 tile_height)
{
	i32 tile_width = tile_height * 2;
	i32 size = (view_size.y * 2 + view_size.x + tile_width - 1) / tile_width;

	initialize(size, tile_height, view_size);
}

void t_isometric_vertex_map_base::initialize(i32 size, i32 tile_height, t_screen_point const& view_size)
{
	base_initialize(size, tile_height, view_size);
	assert(m_rows->size() == m_size);
	m_size++;

	std::vector<t_isometric_map_row_data>& rows = *m_rows;
	std::vector<t_isometric_map_row_data>  tile_rows(m_size);

	tile_rows.swap(rows);
	rows.front() = tile_rows.front();
	rows.front().end++;
	m_cell_count = rows.front().end - rows.front().start;
	for (i32 i = 1; i < rows.size() - 1; i++)
	{
		t_isometric_map_row_data& row = rows[i];
		t_isometric_map_row_data& tile_row = tile_rows[i];
		t_isometric_map_row_data& previous_tile_row = tile_rows[i - 1];

		row.start = tile_row.start < previous_tile_row.start ? tile_row.start : previous_tile_row.start;
		row.end = (tile_row.end > previous_tile_row.end ? tile_row.end : previous_tile_row.end) + 1;
		row.offset = m_cell_count - row.start;
		m_cell_count += row.end - row.start;
	}
	rows.back().start = tile_rows.back().start;
	rows.back().end = tile_rows.back().end + 1;
	rows.back().offset = m_cell_count - rows.back().start;
	m_cell_count += rows.back().end - rows.back().start;
}
