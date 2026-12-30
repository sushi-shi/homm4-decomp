// Colors of 16 bits, in the layout of the screen: 5 bits of red, 5 or 6 of green and 5 of blue.
#ifndef CONVERT_16_BIT_H
#define CONVERT_16_BIT_H

#include "fixed_ints.h"
#include "pixel_24.h"

// Is told when the layout of the screen changes.
class t_pixel_mask_viewer
{
public:
	t_pixel_mask_viewer();
	virtual ~t_pixel_mask_viewer();

	virtual void on_pixel_masks_changed() = 0;
};

// The bits of each color, and how far a color of 8 bits is shifted: red and green to the
// left, blue to the right.
extern i32 g_red_16_bit_mask;
extern i32 g_green_16_bit_mask;
extern i32 g_blue_16_bit_mask;
extern i32 g_red_16_bit_shift;
extern i32 g_green_16_bit_shift;
extern i32 g_blue_16_bit_shift;

// What is left of each color after dividing it by 2, 4, 8 or 16.
extern i32 g_alpha_half_mask;
extern i32 g_alpha_4th_mask;
extern i32 g_alpha_8th_mask;
extern i32 g_alpha_16th_mask;

// The same for colors that stand four bits further left.
extern i32 g_red_16_bit_mask_shifted;
extern i32 g_green_16_bit_mask_shifted;
extern i32 g_blue_16_bit_mask_shifted;

// For calculating with red and blue in one number, with green in another one, or
// behind them in the same one.
extern i32 g_inverse_green_16_bit_mask;
extern i32 g_red_blue_16_bit_mask;
extern i32 g_red_blue_16_bit_mask_shifted;
extern i32 g_green_red_blue_16_bit_mask;
extern i32 g_green_red_blue_16_bit_mask_shifted;

void set_pixel_masks(u16 red_mask, u16 green_mask, u16 blue_mask);

u16 const k_black = 0; // in each layout

inline u16 convert_to_16_bit(i32 red, i32 green, i32 blue)
{
	return ((red << g_red_16_bit_shift) & g_red_16_bit_mask) | ((green << g_green_16_bit_shift) & g_green_16_bit_mask)
	     | (blue >> g_blue_16_bit_shift);
}

inline u16 convert_to_16_bit(t_pixel_24 const& color)
{
	return ((color.red << g_red_16_bit_shift) & g_red_16_bit_mask)
	     | ((color.green << g_green_16_bit_shift) & g_green_16_bit_mask) | (color.blue >> g_blue_16_bit_shift);
}

inline u8 red_channel(u16 color)
{
	return (color & g_red_16_bit_mask) >> g_red_16_bit_shift;
}
inline u8 green_channel(u16 color)
{
	return (color & g_green_16_bit_mask) >> g_green_16_bit_shift;
}
inline u8 blue_channel(u16 color)
{
	return (color & g_blue_16_bit_mask) << g_blue_16_bit_shift;
}

inline t_pixel_24 convert_to_24_bit(u16 color)
{
	return t_pixel_24(red_channel(color), green_channel(color), blue_channel(color));
}

// Mixes a color into another one, each of the three parts by itself.
//
// Never called.
//
// Ours, not proven: the name and the body.
inline i32 alpha_blend16_by_channel(i32 background, i32 color, i32 opacity)
{
	i32 blue = background & g_blue_16_bit_mask;
	i32 green = background & g_green_16_bit_mask;
	i32 red = background & g_red_16_bit_mask;
	i32 blue_difference = (color & g_blue_16_bit_mask) - blue;
	i32 green_difference = (color & g_green_16_bit_mask) - green;
	i32 red_difference = (color & g_red_16_bit_mask) - red;

	blue = (blue_difference * opacity + (blue << 4)) & g_blue_16_bit_mask_shifted;
	green = (green_difference * opacity + (green << 4)) & g_green_16_bit_mask_shifted;
	red = (red_difference * opacity + (red << 4)) & g_red_16_bit_mask_shifted;
	return (blue | green | red) >> 4;
}

// What is left of an opacity when another one, or the one of the whole, comes on top.
inline i32 multiply_alpha16(i32 left, i32 right)
{
	return left * right / 15;
}

// A color with a sixteenth of its brightness.
//
// Never called.
inline i32 alpha_1(i32 color)
{
	return (color & g_alpha_16th_mask) >> 4;
}

// A color with an eighth of its brightness, 2 of 16 parts.
//
// Never called.
inline i32 alpha_2(i32 color)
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
inline i32 alpha_4(i32 color)
{
	return (color & g_alpha_4th_mask) >> 2;
}

// A color with half of its brightness, 8 of 16 parts.
inline i32 alpha_8(i32 color)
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
inline i32 alpha_blend16(i32 background, i32 color, i32 opacity)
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
