// Colors of 16 bits, in the layout of the screen: 5 bits of red, 5 or 6 of green and 5 of blue.
#ifndef CONVERT_16_BIT_H
#define CONVERT_16_BIT_H

#include "pixel_24.h"

// Is told when the layout of the screen changes.
class t_pixel_mask_viewer
{
public:
	t_pixel_mask_viewer();
	virtual ~t_pixel_mask_viewer();

	virtual void on_pixel_masks_changed() = 0;
};

// The bits of each color, and how far a color of 8 bits is shifted: red and green to the left, blue to the right.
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

// For calculating with red and blue in one number, with green in another one, or behind them in the same one.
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

// Mixes a color into another one; an opacity of 15 covers it.
inline int alpha_blend16(int background, int color, int opacity)
{
	if (opacity == 0)
		return background;

	opacity += (opacity >> 3) & 1;

	int green = background & g_green_16_bit_mask;
	int red_blue = background & g_red_blue_16_bit_mask;

	green = ((color & g_green_16_bit_mask) - green) * opacity + (green << 4);
	red_blue = ((color & g_red_blue_16_bit_mask) - red_blue) * opacity + (red_blue << 4);
	return ((red_blue & g_red_blue_16_bit_mask_shifted) + (green & g_green_16_bit_mask_shifted)) >> 4;
}

#endif
