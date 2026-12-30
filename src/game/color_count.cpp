// Evidence: the debug build has t_color_count here. Nothing in the game reduces the colors of a
// picture any more, so the linker left out every function of the file.
#include "precompiled.h"

#include "color_count.h"

#include "color_cube.h"
#include "pixel_24.h"

// Dead in retail (never called).
//
// Evidence: the size in the debug map gives three bytes and one int. That the count begins at 1
// is a guess.
t_color_count::t_color_count(t_pixel_24 const& color)
{
	m_color[k_axis_red] = color.red;
	m_color[k_axis_green] = color.green;
	m_color[k_axis_blue] = color.blue;
	m_count = 1;
}
