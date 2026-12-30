// The cells of the battlefield that get a color, such as those that a creature can reach.
//
// Evidence: a class of Complete, which the debug map does not have; all names are
// ours. The constructor 0x005e8940 fills all cells with 0, and begins the colors with one that
// nobody sees, so that the first real color gets the number 1.
#ifndef COMBAT_AREA_SHADER_MAP_H
#define COMBAT_AREA_SHADER_MAP_H

#include <vector>

#include "isometric_map.h"
#include "map_point_2d.h"
#include "map_rect_2d.h"

class t_combat_area_shader_map
{
public:
	enum
	{
		k_no_color // of a cell that stays as it is: the shader does not draw its pixels
	};

	t_combat_area_shader_map(int size);

	static t_map_rect_2d const k_no_bounds; // of a map without colors

	// The number that the cells get for the color.
	unsigned char add_color(unsigned short color)
	{
		m_colors.push_back(color);
		return m_colors.size() - 1;
	}
	t_map_rect_2d const& get_bounds() const
	{
		return m_bounds;
	}
	t_isometric_map<unsigned char> const& get_cells() const
	{
		return m_cells;
	}
	std::vector<unsigned short> const& get_colors() const
	{
		return m_colors;
	}
	bool is_empty() const
	{
		return m_bounds == k_no_bounds;
	}
	void set(t_map_point_2d const& point, unsigned char color);

private:
	t_map_rect_2d                  m_bounds; // of the cells that were set
	std::vector<unsigned short>    m_colors;
	t_isometric_map<unsigned char> m_cells;
}; // SIZE(t_combat_area_shader_map, 0x4c)

#endif
