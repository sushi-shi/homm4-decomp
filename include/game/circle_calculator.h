// Runs over the cells of a circle, or of a ring, from the inside to the outside.
//
// Evidence: get_next_point (0x0050dec0) and the constructor 0x0050e080 of the ring. The debug map
// has the names of the functions and tables, and the name of this file. The names bigger, smaller
// and k_max_offset stand in its asserts: length and checksum of the six texts fit only with them.
#ifndef CIRCLE_CALCULATOR_H
#define CIRCLE_CALCULATOR_H

#include <assert.h>
#include <math.h>

#include "elements_of.h"
#include "map_point_2d.h"
#include "square.h"

class t_circle_calculator
{
public:
	t_circle_calculator(t_map_point_2d const& center);

	bool get_next_point(t_map_point_2d& point);

protected:
	enum
	{
		k_offset_count = 5356,
		k_max_offset = 102
	};

	struct t_offset
	{
		unsigned char bigger;
		unsigned char smaller;
	};

	t_circle_calculator(t_map_point_2d const& center, short stop_point);

	static t_offset const k_offsets[k_offset_count]; // of an eighth of the circle, by the distance

	short           m_stop_point;
	t_map_point_2d  m_center;
	t_offset const* m_cur_offset;
	t_map_point_2d  m_points[8]; // that the offset stands for
	int             m_point_count;
	t_map_point_2d* m_next_point;
};

inline t_circle_calculator::t_circle_calculator(t_map_point_2d const& center)
	: m_stop_point(k_offset_count), m_center(center), m_cur_offset(k_offsets - 1)
{
	m_point_count = 0;
	m_next_point = m_points;
	assert(k_offsets[ELEMENTS_OF(k_offsets) - 1].smaller == k_max_offset);
	assert(k_offsets[ELEMENTS_OF(k_offsets) - 1].bigger == k_max_offset);
}

inline t_circle_calculator::t_circle_calculator(t_map_point_2d const& center, short stop_point)
	: m_stop_point(stop_point), m_center(center), m_cur_offset(k_offsets - 1)
{
	m_point_count = 0;
	m_next_point = m_points;
	assert(k_offsets[ELEMENTS_OF(k_offsets) - 1].smaller == k_max_offset);
	assert(k_offsets[ELEMENTS_OF(k_offsets) - 1].bigger == k_max_offset);
}

inline bool t_circle_calculator::get_next_point(t_map_point_2d& point)
{
	if (m_next_point == m_points + m_point_count)
	{
		m_cur_offset++;
		if (m_cur_offset >= k_offsets + m_stop_point)
			return false;
		if (m_cur_offset->bigger == 0)
		{
			m_point_count = 1;
			m_points[0] = m_center;
		}
		else
		{
			m_points[0] = m_center + t_map_point_2d(m_cur_offset->bigger, m_cur_offset->smaller);
			m_points[1] = m_center + t_map_point_2d(-m_cur_offset->bigger, m_cur_offset->smaller);
			if (m_cur_offset->bigger != m_cur_offset->smaller)
			{
				m_points[2] = m_center + t_map_point_2d(m_cur_offset->smaller, m_cur_offset->bigger);
				m_points[3] = m_center + t_map_point_2d(m_cur_offset->smaller, -m_cur_offset->bigger);
				if (m_cur_offset->smaller == 0)
					m_point_count = 4;
				else
				{
					m_points[4] = m_center + t_map_point_2d(m_cur_offset->bigger, -m_cur_offset->smaller);
					m_points[5] = m_center + t_map_point_2d(-m_cur_offset->bigger, -m_cur_offset->smaller);
					m_points[6] = m_center + t_map_point_2d(-m_cur_offset->smaller, m_cur_offset->bigger);
					m_points[7] = m_center + t_map_point_2d(-m_cur_offset->smaller, -m_cur_offset->bigger);
					m_point_count = 8;
				}
			}
			else
			{
				m_points[2] = m_center + t_map_point_2d(m_cur_offset->bigger, -m_cur_offset->smaller);
				m_points[3] = m_center + t_map_point_2d(-m_cur_offset->bigger, -m_cur_offset->smaller);
				m_point_count = 4;
			}
		}
		m_next_point = m_points;
	}
	point = *m_next_point;
	m_next_point++;
	return true;
}

class t_ring_calculator : public t_circle_calculator
{
public:
	t_ring_calculator(t_map_point_2d const& center, int inner_diameter, int outer_diameter);

private:
	enum
	{
		k_diameter_count = 206
	};

	static short const k_start_points[k_diameter_count]; // the first offset of each diameter
	static short const k_stop_points[k_diameter_count];
};

inline t_ring_calculator::t_ring_calculator(t_map_point_2d const& center, int inner_diameter, int outer_diameter)
	: t_circle_calculator(center, k_stop_points[outer_diameter])
{
	assert(k_stop_points[ELEMENTS_OF(k_stop_points) - 1] != 0);
	assert(inner_diameter < ELEMENTS_OF(k_stop_points));
	assert(inner_diameter >= 0);
	assert(outer_diameter < ELEMENTS_OF(k_stop_points));
	assert(outer_diameter >= 0);
	assert(outer_diameter >= inner_diameter);

	m_cur_offset = k_offsets + k_start_points[inner_diameter] - 1;

	assert(m_cur_offset == k_offsets - 1
	       || sqrt(square((int)(m_cur_offset->bigger)) + square((int)(m_cur_offset->smaller)))
	              < inner_diameter / 2.0);
	assert(sqrt(square((int)((m_cur_offset + 1)->bigger)) + square((int)((m_cur_offset + 1)->smaller)))
	       >= inner_diameter / 2.0);
	assert(k_stop_points[outer_diameter] == 0
	       || sqrt(square((int)(k_offsets[m_stop_point - 1].bigger))
	                   + square((int)(k_offsets[m_stop_point - 1].smaller)))
	              <= outer_diameter / 2.0);
	assert(sqrt(square((int)(k_offsets[m_stop_point].bigger)) + square((int)(k_offsets[m_stop_point].smaller)))
	       > outer_diameter / 2.0);
}

#endif
