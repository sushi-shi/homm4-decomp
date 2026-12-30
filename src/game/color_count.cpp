#include "precompiled.h"

#include "color_count.h"

#include "color_cube.h"
#include "pixel_24.h"

// Never called.
t_color_count::t_color_count(t_pixel_24 const& color)
{
	m_color[k_axis_red] = color.red;
	m_color[k_axis_green] = color.green;
	m_color[k_axis_blue] = color.blue;
	m_count = 1;
}
