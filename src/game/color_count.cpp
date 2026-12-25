// How often a color stands in a picture.
//
// Evidence: the debug build has t_color_count here. Nothing in the game reduces the colors of a
// picture any more, so the linker left out every function of the file.
#include "precompiled.h"

#include "color_count.h"

#include "pixel_24.h"

// Dead in retail (never called).
//
// Evidence: the size in the debug map gives three bytes and one int. That the count begins at 1
// is a guess.
t_color_count::t_color_count(t_pixel_24 const& color)
{
	m_color[0] = color.red;
	m_color[1] = color.green;
	m_color[2] = color.blue;
	m_count = 1;
}
