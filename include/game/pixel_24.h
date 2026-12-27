// A color of 24 bits, as Windows bitmaps store it.
#ifndef PIXEL_24_H
#define PIXEL_24_H

#include "fixed_ints.h"

struct t_pixel_24
{
	t_pixel_24()
	{
	}
	t_pixel_24(u8 new_red, u8 new_green, u8 new_blue)
		: blue(new_blue), green(new_green), red(new_red)
	{
	}
	// Red stands in the bits 16 to 23, as in Direct Draw.
	t_pixel_24(u32 color)
		: blue(color), green(color >> 8), red(color >> 16)
	{
	}
	operator u32() const
	{
		return blue | (green << 8) | (red << 16);
	}

	u8 blue;
	u8 green;
	u8 red;
};

#endif
