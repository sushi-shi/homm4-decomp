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

	unsigned char blue;
	unsigned char green;
	unsigned char red;
};

#endif
