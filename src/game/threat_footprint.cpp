#include "precompiled.h"

#include "threat_footprint.h"

#include <map>

#include "angle.h"
#include "map_point_2d.h"

namespace
{
	struct t_key
	{
		t_key(i32 size, t_direction direction, i32 arc)
		{
			this->size = size;
			this->direction = direction;
			this->arc = arc;
		}

		i32         size;
		t_direction direction;
		i32         arc;
	};

	bool operator<(t_key const& left, t_key const& right);
}

// The creature stands in the middle of the square. It threatens the cells whose centers lie in the
// circle that fills the square, and in the arc. Here the size is 7 and the direction southeast,
// which is to the right:
//
//      arc 360            arc 200            arc 90
//      . . # # # . .      . . . # # . .      . . . . . . .
//      . # # # # # .      . . . # # # .      . . . . . # .
//      # # # # # # #      . . . # # # #      . . . . # # #
//      # # # # # # #      . . . # # # #      . . . . # # #
//      # # # # # # #      . . . # # # #      . . . . # # #
//      . # # # # # .      . . . # # # .      . . . . . # .
//      . . # # # . .      . . . # # . .      . . . . . . .
//
// Retail bug: with an arc of 360 degrees the directions of the threatened cells never get a value.
// It does no harm, because t_battlefield::add_threat() only counts along and does not look at them.
t_threat_footprint::t_threat_footprint(i32 size, t_direction direction, i32 arc)
{
	i32                                  row;
	i32                                  column;
	i32                                  maximum;
	i32                                  middle_angle;
	i32                                  angle;
	i32                                  x;
	i32                                  y;
	std::vector<bool>::iterator          cell;
	std::vector<t_direction>::iterator   cell_direction;
	t_direction                          current_direction;
	bool                                 is_threatened;

	maximum = size * size;
	m_size = size;
	m_arc = arc;
	m_direction = direction;
	middle_angle = get_angle(direction);
	m_angles.resize(maximum);
	m_cells.resize(maximum);
	cell = m_cells.begin();
	cell_direction = m_angles.begin();
	y = 1 - size;
	for (row = 0; row < size; row++)
	{
		x = 1 - size;
		for (column = 0; column < size; column++)
		{
			i32 x_squared = x * x;
			i32 y_squared = y * y;

			is_threatened = y_squared + x_squared <= maximum;
			if (is_threatened && arc < 360)
			{
				angle = get_angle(t_map_point_2d(y, x));
				current_direction = get_direction(angle);

				i32 difference = get_difference(angle, middle_angle);

				if (difference * 2 > arc)
					is_threatened = false;
			}
			*cell++ = is_threatened;
			if (is_threatened)
				*cell_direction++ = current_direction;
			else
				*cell_direction++ = k_direction_count;
			x += 2;
		}
		y += 2;
	}
}

namespace
{
	bool operator<(t_key const& left, t_key const& right)
	{
		if (left.size != right.size)
			return left.size < right.size;
		if (left.direction != right.direction)
			return left.direction < right.direction;
		return left.arc < right.arc;
	}
}

t_threat_footprint const& get_threat_footprint(i32 size, t_direction direction, i32 arc)
{
	static std::map<t_key, t_threat_footprint> footprints;

	std::map<t_key, t_threat_footprint>::iterator position;
	t_key                                         key(size, direction, arc);

	position = footprints.find(key);
	if (position == footprints.end())
		position = footprints.insert(std::make_pair(key, t_threat_footprint(size, direction, arc))).first;
	return position->second;
}
