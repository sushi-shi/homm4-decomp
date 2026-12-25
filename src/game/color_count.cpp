#include "precompiled.h"

#include "color_count.h"

#include "pixel_24.h"

// Never called.
t_color_count::t_color_count(t_pixel_24 const& color)
{
	m_color[0] = color.red;
	m_color[1] = color.green;
	m_color[2] = color.blue;
	m_count = 1;
}
