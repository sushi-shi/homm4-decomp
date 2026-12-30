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

unsigned short const k_black = 0; // in each layout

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

// Mixes a color into another one, each of the three parts by itself.
//
// Dead in retail (never called).
//
// FLAGGED FOR CLEANUP (accepted for 100%): the name and the body. That a function stands here which
// uses g_blue_, g_green_ and g_red_16_bit_mask_shifted in this order is proven.
//
// Evidence: the variables above lie in the .bss of convert_16_bit.cpp in the reverse order of their
// first use, and an inline function of this header is a use. Between blue_channel() and alpha_4()
// the original uses these three, then g_alpha_16th_mask, then g_alpha_8th_mask. No program holds a
// copy of a function there and the debug build lists none, so nobody called them.
inline int alpha_blend16_by_channel(int background, int color, int opacity)
{
	int blue = background & g_blue_16_bit_mask;
	int green = background & g_green_16_bit_mask;
	int red = background & g_red_16_bit_mask;
	int blue_difference = (color & g_blue_16_bit_mask) - blue;
	int green_difference = (color & g_green_16_bit_mask) - green;
	int red_difference = (color & g_red_16_bit_mask) - red;

	blue = (blue_difference * opacity + (blue << 4)) & g_blue_16_bit_mask_shifted;
	green = (green_difference * opacity + (green << 4)) & g_green_16_bit_mask_shifted;
	red = (red_difference * opacity + (red << 4)) & g_red_16_bit_mask_shifted;
	return (blue | green | red) >> 4;
}

// What is left of an opacity when another one, or the one of the whole, comes on top.
inline int multiply_alpha16(int left, int right)
{
	return left * right / 15;
}

// A color with a sixteenth of its brightness.
//
// Dead in retail (never called).
//
// Evidence: the use of g_alpha_16th_mask in front of the other three masks of this kind, see
// alpha_blend16_by_channel. alpha_4() and alpha_8() are names of the debug build, and this one and
// alpha_2() complete their row, in the order in which the original uses the masks.
inline int alpha_1(int color)
{
	return (color & g_alpha_16th_mask) >> 4;
}

// A color with an eighth of its brightness, 2 of 16 parts.
//
// Dead in retail (never called).
//
// Evidence: the use of g_alpha_8th_mask, as for alpha_1().
inline int alpha_2(int color)
{
	return (color & g_alpha_8th_mask) >> 3;
}

// A color with a quarter of its brightness, 4 of 16 parts.
//
// The masks leave out the lowest bits of each part, so that none of them gets into the next part
// when the color is shifted. On a screen with 5, 6 and 5 bits:
//
//     the color             r r r r r g g g g g g b b b b b
//     g_alpha_half_mask     r r r r . g g g g g . b b b b .     then one bit to the right
//     g_alpha_4th_mask      r r r . . g g g g . . b b b . .     then two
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
//
// It counts in sixteenths, so 8 to 15 become 9 to 16. Red and blue are mixed in one number: between
// them is the place of green, which is mixed for itself, and there the product finds room.
//
//     red and blue             rrrrr......bbbbb
//     16 times as much     rrrrrrrrr..bbbbbbbbb
//     what is kept         rrrrr......bbbbb....     then four bits to the right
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
