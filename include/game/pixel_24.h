// A color of 24 bits, as Windows bitmaps store it.
#ifndef PIXEL_24_H
#define PIXEL_24_H

struct t_pixel_24
{
	t_pixel_24()
	{
	}
	t_pixel_24(unsigned char new_red, unsigned char new_green, unsigned char new_blue)
		: blue(new_blue), green(new_green), red(new_red)
	{
	}
	// Red stands in the bits 16 to 23, as in Direct Draw.
	t_pixel_24(unsigned long color)
		: blue(color), green(color >> 8), red(color >> 16)
	{
	}
	operator unsigned long() const
	{
		return blue | (green << 8) | (red << 16);
	}

	unsigned char blue;
	unsigned char green;
	unsigned char red;
}; // SIZE(t_pixel_24, 0x3)

#endif
