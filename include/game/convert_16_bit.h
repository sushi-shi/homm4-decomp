// Colors of 16 bits, in the layout of the screen: 5 bits of red, 5 or 6 of green and 5 of blue.
#ifndef CONVERT_16_BIT_H
#define CONVERT_16_BIT_H

#include "pixel_24.h"

// Evidence: the variables below lie in the .bss of convert_16_bit.cpp in the reverse order of
// their first use, and an inline function of this header is a use. Between blue_channel() and
// alpha_4() the original had uses of g_blue_, g_green_ and g_red_16_bit_mask_shifted, then of
// g_alpha_16th_mask and g_alpha_8th_mask: lost functions that nobody calls. No program holds a
// copy and the debug build lists none. The last two complete the row of alpha_4() and alpha_8():
// alpha_1(), `>> 4`, and alpha_2(), `>> 3`. With them and one for the shifted masks all variables
// lie as in the original.

// Is told when the layout of the screen changes.
class t_pixel_mask_viewer
{
public:
	t_pixel_mask_viewer();
	virtual ~t_pixel_mask_viewer();

	virtual void on_pixel_masks_changed() = 0;
}; // SIZE(t_pixel_mask_viewer, 0x4)

// The bits of each color, and how far a color of 8 bits is shifted: red and green to the
// left, blue to the right.
extern int g_red_16_bit_mask;
extern int g_green_16_bit_mask;
extern int g_blue_16_bit_mask;
extern int g_red_16_bit_shift;
extern int g_green_16_bit_shift;
extern int g_blue_16_bit_shift;

// What is left of each color after dividing it by 2, 4, 8 or 16.
extern int g_alpha_half_mask;
extern int g_alpha_4th_mask;
extern int g_alpha_8th_mask;
extern int g_alpha_16th_mask;

// The same for colors that stand four bits further left.
extern int g_red_16_bit_mask_shifted;
extern int g_green_16_bit_mask_shifted;
extern int g_blue_16_bit_mask_shifted;

// For calculating with red and blue in one number, with green in another one, or
// behind them in the same one.
extern int g_inverse_green_16_bit_mask;
extern int g_red_blue_16_bit_mask;
extern int g_red_blue_16_bit_mask_shifted;
extern int g_green_red_blue_16_bit_mask;
extern int g_green_red_blue_16_bit_mask_shifted;

void set_pixel_masks(unsigned short red_mask, unsigned short green_mask, unsigned short blue_mask);

inline unsigned short convert_to_16_bit(int red, int green, int blue)
{
	return ((red << g_red_16_bit_shift) & g_red_16_bit_mask) | ((green << g_green_16_bit_shift) & g_green_16_bit_mask)
	     | (blue >> g_blue_16_bit_shift);
}

inline unsigned short convert_to_16_bit(t_pixel_24 const& color)
{
	return ((color.red << g_red_16_bit_shift) & g_red_16_bit_mask)
	     | ((color.green << g_green_16_bit_shift) & g_green_16_bit_mask) | (color.blue >> g_blue_16_bit_shift);
}

inline unsigned char red_channel(unsigned short color)
{
	return (color & g_red_16_bit_mask) >> g_red_16_bit_shift;
}
inline unsigned char green_channel(unsigned short color)
{
	return (color & g_green_16_bit_mask) >> g_green_16_bit_shift;
}
inline unsigned char blue_channel(unsigned short color)
{
	return (color & g_blue_16_bit_mask) << g_blue_16_bit_shift;
}

inline t_pixel_24 convert_to_24_bit(unsigned short color)
{
	return t_pixel_24(red_channel(color), green_channel(color), blue_channel(color));
}

// What is left of an opacity when another one, or the one of the whole, comes on top.
inline int multiply_alpha16(int left, int right)
{
	return left * right / 15;
}

// A color with a quarter of its brightness, 4 of 16 parts.
inline int alpha_4(int color)
{
	return (color & g_alpha_4th_mask) >> 2;
}

// A color with half of its brightness, 8 of 16 parts.
inline int alpha_8(int color)
{
	return (color & g_alpha_half_mask) >> 1;
}

// Mixes a color into another one; an opacity of 15 covers it.
inline int alpha_blend16(int background, int color, int opacity)
{
	if (opacity == 0)
		return background;

	opacity += (opacity >> 3) & 1;

	return (((((color & g_red_blue_16_bit_mask) - (background & g_red_blue_16_bit_mask)) * opacity
	          + ((background & g_red_blue_16_bit_mask) << 4)) & g_red_blue_16_bit_mask_shifted)
	      + ((((color & g_green_16_bit_mask) - (background & g_green_16_bit_mask)) * opacity
	          + ((background & g_green_16_bit_mask) << 4)) & g_green_16_bit_mask_shifted)) >> 4;
}

#endif
