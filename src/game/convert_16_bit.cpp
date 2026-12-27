#include "precompiled.h"

#include "convert_16_bit.h"

#include "vector_set.h"

i32 g_red_16_bit_mask;
i32 g_green_16_bit_mask;
i32 g_blue_16_bit_mask;
i32 g_red_16_bit_shift;
i32 g_green_16_bit_shift;
i32 g_blue_16_bit_shift;
i32 g_alpha_half_mask;
i32 g_alpha_4th_mask;
i32 g_alpha_8th_mask;
i32 g_alpha_16th_mask;
i32 g_red_16_bit_mask_shifted;
i32 g_green_16_bit_mask_shifted;
i32 g_blue_16_bit_mask_shifted;
i32 g_red_blue_16_bit_mask;
i32 g_red_blue_16_bit_mask_shifted;
i32 g_inverse_green_16_bit_mask;
// Never read.
i32 g_inverse_green_16_bit_mask_shifted;
i32 g_num_red_green_forward_shift;
i32 g_num_reg_green_backward_shift;
i32 g_green_red_blue_16_bit_mask;
i32 g_green_red_blue_16_bit_mask_shifted;

namespace
{
	typedef t_vector_set<t_pixel_mask_viewer*> t_pixel_mask_viewer_ptrs;

	inline t_pixel_mask_viewer_ptrs& get_pixel_mask_viewer_ptrs()
	{
		static t_pixel_mask_viewer_ptrs instance;

		return instance;
	}
}

static i32 count_mask_bits16(i32 mask)
{
	i32 result = 0;

	for (i32 i = 0; i < 16; i++)
	{
		if (mask & 1)
			result++;
		mask >>= 1;
	}
	return result;
}

void set_pixel_masks(u16 red_mask, u16 green_mask, u16 blue_mask)
{
	bool           red_found = false;
	bool           green_found = false;
	bool           blue_found = false;
	u16 bit = 0x8000;
	i32            i;

	g_blue_16_bit_mask = blue_mask;
	g_blue_16_bit_mask_shifted = g_blue_16_bit_mask << 4;
	g_green_16_bit_mask = green_mask;
	g_green_16_bit_mask_shifted = g_green_16_bit_mask << 4;
	g_red_16_bit_mask = red_mask;
	g_red_16_bit_mask_shifted = g_red_16_bit_mask << 4;
	g_alpha_half_mask = (red_mask & (red_mask << 1)) + (green_mask & (green_mask << 1))
	                  + (blue_mask & (blue_mask << 1));
	g_alpha_4th_mask = g_alpha_half_mask & (g_alpha_half_mask << 1);
	g_alpha_8th_mask = g_alpha_4th_mask & (g_alpha_half_mask << 2);
	g_alpha_16th_mask = g_alpha_8th_mask & (g_alpha_half_mask << 3);

	for (i = 15; i >= 0; i--)
	{
		if (!red_found && (bit & red_mask) != 0)
		{
			red_found = true;
			g_red_16_bit_shift = i - 7;
		}
		if (!green_found && (bit & green_mask) != 0)
		{
			green_found = true;
			g_green_16_bit_shift = i - 7;
		}
		if (!blue_found && (bit & blue_mask) != 0)
		{
			blue_found = true;
			g_blue_16_bit_shift = 7 - i;
		}
		bit >>= 1;
	}

	static t_pixel_mask_viewer_ptrs&         viewers = get_pixel_mask_viewer_ptrs();
	t_pixel_mask_viewer_ptrs::const_iterator viewer;

	for (viewer = viewers.begin(); viewer != viewers.end(); ++viewer)
		(*viewer)->on_pixel_masks_changed();

	g_red_blue_16_bit_mask = g_red_16_bit_mask | g_blue_16_bit_mask;
	g_red_blue_16_bit_mask_shifted = g_red_16_bit_mask_shifted | g_blue_16_bit_mask_shifted;
	g_inverse_green_16_bit_mask = ~g_green_16_bit_mask;

	i32 shift = count_mask_bits16(red_mask) * 2 + count_mask_bits16(green_mask);
	i32 num_blue = count_mask_bits16(green_mask); // Unused; it counts the green mask again

	g_green_red_blue_16_bit_mask = (g_green_16_bit_mask << shift) | g_red_blue_16_bit_mask;
	g_green_red_blue_16_bit_mask_shifted = g_green_red_blue_16_bit_mask << 4;
}

t_pixel_mask_viewer::t_pixel_mask_viewer()
{
	get_pixel_mask_viewer_ptrs().insert(this);
}

t_pixel_mask_viewer::~t_pixel_mask_viewer()
{
	get_pixel_mask_viewer_ptrs().erase(this);
}
