// The cells of the battlefield that get a color, such as those that a creature can reach.
//
// Evidence: a class of Complete, which the debug map does not have; all names are ours. The constructor 0x005E8940 fills all
// cells with 0, and begins the colors with one that stands for none.
#ifndef COMBAT_AREA_SHADER_MAP_H
#define COMBAT_AREA_SHADER_MAP_H

#include <vector>

#include "isometric_map.h"
#include "map_point_2d.h"
#include "map_rect_2d.h"

class t_combat_area_shader_map
{
public:
	t_combat_area_shader_map(int size);

	// The number that the cells get for the color.
	unsigned char add_color(unsigned short color)
	{
		m_colors.push_back(color);
		return m_colors.size() - 1;
	}
	void set(t_map_point_2d const& point, unsigned char color);

private:
	t_map_rect_2d                  m_bounds; // of the cells that were set
	std::vector<unsigned short>    m_colors;
	t_isometric_map<unsigned char> m_cells;
};

#endif
