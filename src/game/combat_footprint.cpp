// The cells that an object of a certain size covers in combat.
#include "precompiled.h"

#include "combat_footprint.h"

#include <map>

#include "map_point_2d.h"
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
		x = 1 - size;
		for (column = 0; column < size; column++)
		{
			*cell++ = y * y + x * x <= maximum;
			x += 2;
		}
		y += 2;
	}
}

VA(0x005fc890, 0x12d)
t_combat_footprint::t_combat_footprint(t_combat_footprint const& left, t_combat_footprint const& right)
{
	t_map_point_2d                       position;
	std::vector<unsigned char>::iterator cell;

	int left_size = left.get_size();
	int right_size = right.get_size();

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
	t_map_point_2d       start;
	t_map_point_2d       end;
	int                  size = get_size();
	int                  other_size = other.get_size();
	t_map_point_2d       point;
	unsigned char const* cells;
	unsigned char const* other_cells;

	start.column = -position.column;
	if (start.column < 0)
		start.column = 0;
	end.column = other_size - position.column;
	if (end.column > size)
		end.column = size;
	if (end.column <= start.column)
		return false;
	start.row = -position.row;
	if (start.row < 0)
		start.row = 0;
	end.row = other_size - position.row;
	if (end.row > size)
		end.row = size;
	cells = (*this)[start.row];
	other_cells = other[start.row + position.row];
	for (point.row = start.row; point.row < end.row; point.row++)
	{
		for (point.column = start.column; point.column < end.column; point.column++)
		{
			if (cells[point.column] && other_cells[point.column + position.column])
				return true;
		}
		cells += size;
		other_cells += other_size;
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
