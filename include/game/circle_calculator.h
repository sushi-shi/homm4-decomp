// Runs over the cells of a circle, or of a ring, from the inside to the outside.
//
// Evidence: get_next_point (0x0050DEC0) and the constructor 0x0050E080 of the ring. The debug map has the names of the
// functions and tables, and the name of this file.
#ifndef CIRCLE_CALCULATOR_H
#define CIRCLE_CALCULATOR_H

#include "map_point_2d.h"

class t_circle_calculator
{
public:
	t_circle_calculator(t_map_point_2d const& center);

	bool get_next_point(t_map_point_2d& point);

protected:
	enum
	{
		k_offset_count = 5356
	};

	struct t_offset // the smaller number is the second
	{
		unsigned char row;
		unsigned char column;
	};

	t_circle_calculator(t_map_point_2d const& center, short stop_point);

	static t_offset const k_offsets[]; // of an eighth of the circle, by the distance

	short           m_stop_point;
	t_map_point_2d  m_center;
	t_offset const* m_offset;
	t_map_point_2d  m_points[8]; // that the offset stands for
	int             m_point_count;
	t_map_point_2d* m_next_point;
};

inline t_circle_calculator::t_circle_calculator(t_map_point_2d const& center)
	: m_stop_point(k_offset_count), m_center(center), m_offset(k_offsets - 1)
{
	m_point_count = 0;
	m_next_point = m_points;
}

inline t_circle_calculator::t_circle_calculator(t_map_point_2d const& center, short stop_point)
	: m_stop_point(stop_point), m_center(center), m_offset(k_offsets - 1)
{
	m_point_count = 0;
	m_next_point = m_points;
}

inline bool t_circle_calculator::get_next_point(t_map_point_2d& point)
{
	if (m_next_point == m_points + m_point_count)
	{
		m_offset++;
		if (m_offset >= k_offsets + m_stop_point)
			return false;
		if (m_offset->row == 0)
		{
			m_point_count = 1;
			m_points[0] = m_center;
		}
		else
		{
			m_points[0] = m_center + t_map_point_2d(m_offset->row, m_offset->column);
			m_points[1] = m_center + t_map_point_2d(-m_offset->row, m_offset->column);
			if (m_offset->row != m_offset->column)
			{
				m_points[2] = m_center + t_map_point_2d(m_offset->column, m_offset->row);
				m_points[3] = m_center + t_map_point_2d(m_offset->column, -m_offset->row);
				if (m_offset->column != 0)
				{
					m_points[4] = m_center + t_map_point_2d(m_offset->row, -m_offset->column);
					m_points[5] = m_center + t_map_point_2d(-m_offset->row, -m_offset->column);
					m_points[6] = m_center + t_map_point_2d(-m_offset->column, m_offset->row);
					m_points[7] = m_center + t_map_point_2d(-m_offset->column, -m_offset->row);
					m_point_count = 8;
				}
				else
					m_point_count = 4;
			}
			else
			{
				m_points[2] = m_center + t_map_point_2d(m_offset->row, -m_offset->column);
				m_points[3] = m_center + t_map_point_2d(-m_offset->row, -m_offset->column);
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
	t_ring_calculator(t_map_point_2d const& center, int inner_radius, int outer_radius);

private:
	static short const k_start_points[]; // the first offset of each radius
	static short const k_stop_points[];
};

inline t_ring_calculator::t_ring_calculator(t_map_point_2d const& center, int inner_radius, int outer_radius)
	: t_circle_calculator(center, k_stop_points[outer_radius])
{
	m_offset = k_offsets + k_start_points[inner_radius] - 1;
}

#endif
