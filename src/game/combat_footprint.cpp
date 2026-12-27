#include "precompiled.h"

#include "combat_footprint.h"

#include <assert.h>
#include <map>

#include "map_point_2d.h"
#include "map_rect_2d.h"

t_combat_footprint::t_combat_footprint()
{
}

t_combat_footprint::t_combat_footprint(i32 size)
{
	i32                         row;
	i32                         column;
	i32                         maximum;
	i32                         x;
	i32                         y;
	t_bool_vector::iterator     cell;

	m_size = size;
	m_cells.resize(size * size);
	maximum = size * size + 2;
	cell = m_cells.begin();
	y = 1 - size;
	for (row = 0; row < size; row++)
	{
		i32 y_squared = y * y;

		x = 1 - size;
		for (column = 0; column < size; column++)
		{
			i32 x_squared = x * x;

			*cell++ = y_squared + x_squared <= maximum;
			x += 2;
		}
		y += 2;
	}
}

t_combat_footprint::t_combat_footprint(t_combat_footprint const& left, t_combat_footprint const& right)
{
	i32                         left_size = left.get_size();
	i32                         right_size = right.get_size();
	t_map_point_2d              position;
	t_bool_vector::iterator     cell;

	m_size = left_size + right_size - 1;
	m_cells.resize(m_size * m_size);
	cell = m_cells.begin();
	for (position.row = 1 - right_size; position.row < left_size; position.row++)
	{
		for (position.column = 1 - right_size; position.column < left_size; position.column++)
			*cell++ = right.overlaps(position, left);
	}
}

t_combat_footprint const& get_combat_footprint(i32 size)
{
	static std::map<i32, t_combat_footprint> footprints;

	std::map<i32, t_combat_footprint>::iterator position;

	position = footprints.find(size);

	if (position == footprints.end())
	{
		t_combat_footprint footprint(size);

		position = footprints.insert(std::make_pair(size, footprint)).first;
	}
	return position->second;
}

bool t_combat_footprint::overlaps(t_map_point_2d const& position, t_combat_footprint const& other) const
{
	t_map_rect_2d  rect;
	t_map_point_2d offset; // Unused
	i32            size = get_size();
	i32            other_size = other.get_size();
	t_map_point_2d point;

	rect.top_left.column = -position.column;
	if (rect.top_left.column < 0)
		rect.top_left.column = 0;
	rect.bottom_right.column = other_size - position.column;
	if (rect.bottom_right.column > size)
		rect.bottom_right.column = size;
	if (rect.bottom_right.column <= rect.top_left.column)
		return false;
	rect.top_left.row = -position.row;
	if (rect.top_left.row < 0)
		rect.top_left.row = 0;
	rect.bottom_right.row = other_size - position.row;
	if (rect.bottom_right.row > size)
		rect.bottom_right.row = size;
	for (point.row = rect.top(); point.row < rect.bottom(); point.row++)
	{
		bool const* cells = m_cells.begin() + point.row * m_size;

		assert(point.row + position.row >= 0);
		assert(point.row + position.row < other_size);

		bool const* other_cells = other[point.row + position.row];

		for (point.column = rect.left(); point.column < rect.right(); point.column++)
		{
			assert(point.column + position.column >= 0);
			assert(point.column + position.column < other_size);
			if (!cells[point.column])
				continue;
			if (other_cells[point.column + position.column])
				return true;
		}
	}
	return false;
}

namespace
{
	struct t_footprint_key
	{
		t_footprint_key(i32 new_left_size, i32 new_right_size)
		{
			left_size = new_left_size;
			right_size = new_right_size;
		}

		i32 left_size;
		i32 right_size;
	};

	inline bool operator<(t_footprint_key const& left, t_footprint_key const& right)
	{
		if (left.left_size != right.left_size)
			return left.left_size < right.left_size;
		return left.right_size < right.right_size;
	}
}

t_combat_footprint const& get_footprint_overlap(i32 left_size, i32 right_size)
{
	static std::map<t_footprint_key, t_combat_footprint> footprints;

	t_footprint_key                                         key(left_size, right_size);
	std::map<t_footprint_key, t_combat_footprint>::iterator position = footprints.find(key);

	if (position == footprints.end())
	{
		t_combat_footprint footprint(get_combat_footprint(left_size), get_combat_footprint(right_size));

		position = footprints.insert(std::make_pair(key, footprint)).first;
	}
	return position->second;
}
