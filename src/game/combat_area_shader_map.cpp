// The cells of the battlefield that get a color.
#include "precompiled.h"
#include "combat_area_shader_map.h"

#include "battlefield_size.h"
#include "va.h"

DATA(0x00aa6d00)
t_map_rect_2d const t_combat_area_shader_map::k_no_bounds(-1, -1, -1, -1);

VA(0x005e8940, 0x128)
t_combat_area_shader_map::t_combat_area_shader_map(int size)
	: m_bounds(k_no_bounds), m_cells(size, 16, k_battlefield_size, 0)
{
	m_colors.push_back(0);
}

// Retail bug: the rectangle gets the opposite corner in place of its size and grows with the distance of the cell from the
// origin. The shader cuts it to the battlefield.
//
// Evidence: 72 %, the original keeps all of the rectangle in registers.
VA(0x005e8a70, 0x9a)
void t_combat_area_shader_map::set(t_map_point_2d const& point, unsigned char color)
{
	m_cells.get(point) = color;

	// Retail bug: the second argument is a size, so the bounds reach far beyond the cell.
	t_map_rect_2d rect(point, point + t_map_point_2d(1, 1));

	if (is_empty())
		m_bounds = rect;
	else
		m_bounds.merge(rect);
}
