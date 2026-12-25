// The cells that an object of a certain size covers in combat.
#include "precompiled.h"

#include "combat_footprint.h"

#include <assert.h>
#include <map>

#include "map_point_2d.h"
#include "map_rect_2d.h"
#include "va.h"

VA(0x005fc750, 0x17)
t_combat_footprint::t_combat_footprint()
{
}

VA(0x005fc770, 0x115)
t_combat_footprint::t_combat_footprint(int size)
{
	int                                  row;
	int                                  column;
	int                                  maximum;
	int                                  x;
	int                                  y;
	std::vector<unsigned char>::iterator cell;

	m_size = size;
	m_cells.resize(size * size);
	maximum = size * size + 2;
	cell = m_cells.begin();
	y = 1 - size;
	for (row = 0; row < size; row++)
	{
		int y_squared = y * y;

		x = 1 - size;
		for (column = 0; column < size; column++)
		{
			int x_squared = x * x;

			*cell++ = y_squared + x_squared <= maximum;
			x += 2;
		}
		y += 2;
	}
}

VA(0x005fc890, 0x12d)
t_combat_footprint::t_combat_footprint(t_combat_footprint const& left, t_combat_footprint const& right)
{
	int                                  left_size = left.get_size();
	int                                  right_size = right.get_size();
	t_map_point_2d                       position;
	std::vector<unsigned char>::iterator cell;

	m_size = left_size + right_size - 1;
	m_cells.resize(m_size * m_size);
	cell = m_cells.begin();
	for (position.row = 1 - right_size; position.row < left_size; position.row++)
	{
		for (position.column = 1 - right_size; position.column < left_size; position.column++)
			*cell++ = right.overlaps(position, left);
	}
}

VA(0x005fc9c0, 0x13f)
t_combat_footprint const& get_combat_footprint(int size)
{
	static std::map<int, t_combat_footprint> footprints;

	std::map<int, t_combat_footprint>::iterator position;

	position = footprints.find(size);

	if (position == footprints.end())
	{
		t_combat_footprint footprint(size);

		position = footprints.insert(std::make_pair(size, footprint)).first;
	}
	return position->second;
}

VA(0x005fcc40, 0xc7)
bool t_combat_footprint::overlaps(t_map_point_2d const& position, t_combat_footprint const& other) const
{
	t_map_rect_2d  rect;
	int            size = get_size();
	int            other_size = other.get_size();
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
		bool const* cells = reinterpret_cast<bool const*>(m_cells.begin()) + point.row * m_size;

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
		t_footprint_key(int new_left_size, int new_right_size)
		{
			left_size = new_left_size;
			right_size = new_right_size;
		}

		int left_size;
		int right_size;
	};

	inline bool operator<(t_footprint_key const& left, t_footprint_key const& right)
	{
		if (left.left_size != right.left_size)
			return left.left_size < right.left_size;
		return left.right_size < right.right_size;
	}
}

VA(0x005fcd10, 0x177)
t_combat_footprint const& get_footprint_overlap(int left_size, int right_size)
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
