// Data for the cells of a part of the adventure map.
//
// Evidence: the inline functions of the debug map.
#ifndef MAP_SEGMENT_OVERLAY_H
#define MAP_SEGMENT_OVERLAY_H

#include <assert.h>
#include <cassert>
#include <vector>

#include "map_rect_2d.h"

template <class t_type>
class t_map_segment_overlay
{
public:
	t_map_segment_overlay(t_map_rect_2d const& extent, t_type const& value)
		: m_extent(extent), m_data(extent.height() * extent.width(), value)
	{
	}

	t_map_rect_2d const& get_extent() const
	{
		return m_extent;
	}

	t_type& operator[](t_map_point_2d const& point)
	{
		return m_data[compute_index(point)];
	}

private:
	unsigned compute_index(t_map_point_2d point) const
	{
		assert(point.row >= m_extent.top_left.row);
		assert(point.column >= m_extent.top_left.column);
		assert(point.row < m_extent.bottom_right.row);
		assert(point.column < m_extent.bottom_right.column);
		point -= m_extent.top_left;
		return point.row * m_extent.width() + point.column;
	}

	t_map_rect_2d       m_extent;
	std::vector<t_type> m_data;
};

#endif
