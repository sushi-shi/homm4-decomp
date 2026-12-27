// How often a color stands in a picture.
#ifndef COLOR_COUNT_H
#define COLOR_COUNT_H

#include "fixed_ints.h"
#include "counted_object.h"

struct t_pixel_24;

struct t_color_count : public t_counted_object
{
	t_color_count(t_pixel_24 const& color);

	u8  m_color[3]; // red, green, blue
	i32            m_count;
	u16 m_index; // in the palette, set by t_color_cube::set_indexes
};

#endif
