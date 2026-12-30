#include "precompiled.h"

#include "draw_adventure_tile.h"

#include "abstract_tile.h"
#include "convert_16_bit.h"
#include "metatile_texture.h"
#include "transition_mask.h"

#include <assert.h>

namespace
{
	int const k_mask_bits = 4; // of a column in the mask of a transition, where a byte holds two

	// The bits just above each color, where the sum of two colors runs over. A color that ran
	// over is set to its maximum.
	DATA_AT(0x00aba610) int g_blue_overflow_mask;
	DATA_AT(0x00aba60c) int g_inverted_blue_overflow_mask;
	DATA_AT(0x00aba608) int g_green_overflow_mask;
	DATA_AT(0x00aba604) int g_inverted_green_overflow_mask;
	DATA_AT(0x00aba600) int g_red_overflow_mask;
	DATA_AT(0x00aba5fc) int g_inverted_red_overflow_mask;
	DATA_AT(0x00aba5f8) int g_overflow_mask;
	// The lowest bit of each color.
	DATA_AT(0x00aba5f4) int g_low_bit_mask;
	DATA_AT(0x00aba5f0) int g_inverted_low_bit_mask;

	class t_local_pixel_mask_viewer : public t_pixel_mask_viewer
	{
	public:
		t_local_pixel_mask_viewer();

		virtual void on_pixel_masks_changed();

	private:
		void compute_masks();
	};

	VA(0x007073d0, 0xac)
	t_local_pixel_mask_viewer::t_local_pixel_mask_viewer()
	{
		compute_masks();
	}

	VA(0x00707480, 0x95)
	void t_local_pixel_mask_viewer::on_pixel_masks_changed()
	{
		compute_masks();
	}

	void t_local_pixel_mask_viewer::compute_masks()
	{
		g_blue_overflow_mask = (g_blue_16_bit_mask << 1) & ~g_blue_16_bit_mask;
		g_inverted_blue_overflow_mask = ~g_blue_overflow_mask;
		g_green_overflow_mask = (g_green_16_bit_mask << 1) & ~g_green_16_bit_mask;
		g_inverted_green_overflow_mask = ~g_green_overflow_mask;
		g_red_overflow_mask = (g_red_16_bit_mask << 1) & ~g_red_16_bit_mask;
		g_inverted_red_overflow_mask = ~g_red_overflow_mask;
		g_overflow_mask = g_blue_overflow_mask | g_green_overflow_mask | g_red_overflow_mask;

		int blue_low_bit = g_blue_16_bit_mask & ~(g_blue_16_bit_mask << 1);
		int green_low_bit = g_green_16_bit_mask & ~(g_green_16_bit_mask << 1);
		int red_low_bit = g_red_16_bit_mask & ~(g_red_16_bit_mask << 1);

		g_low_bit_mask = blue_low_bit | green_low_bit | red_low_bit;
		g_inverted_low_bit_mask = ~g_low_bit_mask;
	}

	DATA_AT(0x00aba5ec)
	t_local_pixel_mask_viewer g_pixel_mask_viewer;

	// Blends the flat tile of a terrain into a composite tile through a mask of four bits a
	// pixel, 15 covering what is there. The tile is the diamond drawn above the
	// draw_adventure_tile that sends such a mask here, and a column is walked by its runs as
	// there. The mask has two pixels in a byte, the low half first, and moves on through the
	// transparent runs as well.
	VA(0x00707550, 0x28d)
	void draw_adventure_tile_4_bit_mask(t_adventure_tile_texture const& source, unsigned short const* palette,
	                                    t_composite_tile_texture& dest, int start_column, int stop_column,
	                                    t_transition_mask const& mask)
	{
		assert(mask.get_bits() == 4);
		for (int column = start_column; column < stop_column; column++)
		{
			int start_row;

			if (column < 32)
				start_row = 31 - column;
			else
				start_row = column - 32;
			start_row /= 2;

			int height = 31 - start_row;

			height -= start_row;

			unsigned char const* source_ptr = source.get_column_ptr(column);
			unsigned char const* mask_ptr = mask.get_column(column);
			int                  mask_shift = 0;
			unsigned short*      dest_ptr = dest.get_column_ptr(column);
			int                  count = *source_ptr++;
			bool                 is_transparent = true;

			for (;;)
			{
				if (count > height)
					count = height;
				if (is_transparent)
				{
					dest_ptr += count;
					mask_ptr += count >> 1;
					if (count & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}
				else
				{
					for (int i = 0; i < count; i++)
					{
						int index = *source_ptr;

						*dest_ptr = alpha_blend16(*dest_ptr, palette[index], (*mask_ptr >> mask_shift) & 15);
						dest_ptr++;
						source_ptr++;
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}
				height -= count;
				if (height <= 0)
					break;
				count = *source_ptr++;
				is_transparent = !is_transparent;
			}
		}
	}

	VA(0x007077e0, 0x2ae)
	void draw_adventure_tile_4_bit_mask(t_composite_tile_texture const& source, t_composite_tile_texture& dest,
	                                    int start_column, int stop_column, t_transition_mask const& mask)
	{
		assert(mask.get_bits() == 4);
		for (int column = start_column; column < stop_column; column++)
		{
			int start_row;

			if (column < 32)
				start_row = (32 - column - 1) / 2;
			else
				start_row = (column - 32) / 2;

			int height = 32 - start_row * 2 - 1;

			unsigned short const* source_ptr = source.get_column_ptr(column);
			unsigned char const*  mask_ptr = mask.get_column(column);
			unsigned short*       dest_ptr = dest.get_column_ptr(column);

			while (height > 1)
			{
				*dest_ptr = alpha_blend16(*dest_ptr, *source_ptr, *mask_ptr & 15);
				dest_ptr++;
				source_ptr++;
				*dest_ptr = alpha_blend16(*dest_ptr, *source_ptr, (*mask_ptr >> 4) & 15);
				dest_ptr++;
				source_ptr++;
				mask_ptr++;
				height -= 2;
			}
			if (height > 0)
				*dest_ptr = alpha_blend16(*dest_ptr, *source_ptr, *mask_ptr & 15);
		}
	}

	// What a half, a quarter, an eighth or a sixteenth of the light leaves of a color. The mask
	// comes first, as in alpha_8() and alpha_4().
	//
	// Evidence: with the shift first, `(color >> 1) & (g_alpha_half_mask >> 1)`, the machine code
	// of these functions is the same, but 0x707a90 adds the two halves of alpha_blend16 in the
	// other order where it draws the right half of a tile, and has other registers there.
	inline unsigned short light_half(unsigned short color)
	{
		return (color & g_alpha_half_mask) >> 1;
	}
	inline unsigned short light_4th(unsigned short color)
	{
		return (color & g_alpha_4th_mask) >> 2;
	}
	inline unsigned short light_8th(unsigned short color)
	{
		return (color & g_alpha_8th_mask) >> 3;
	}
	inline unsigned short light_16th(unsigned short color)
	{
		return (color & g_alpha_16th_mask) >> 4;
	}

	// The light as a number of 17 bits. The step goes from 0, which is black, over 16, which leaves
	// the color alone, to 32, which doubles it. In between a half, a fourth, an eighth and a
	// sixteenth of the color are added or taken off, one for each bit of the distance from 16:
	// step 21 is 16 + 4 + 1 and adds a fourth and a sixteenth, step 6 is 16 - 8 - 2 and takes off a
	// half and an eighth.
	//
	//     16         11 10       9 8          0
	//     +------------+----------+-----------+
	//     |    step    | quarters |  rounded  |
	//     +------------+----------+-----------+
	//
	// The quarters say how many pixels of a square of two by two get the next step (#), so that
	// lights between two steps look smooth:
	//
	//     quarters     0       1       2       3
	//     even row    . .     . .     . #     . #
	//     odd row     . .     . #     # .     # #
	//
	// Chosen for the match, not proven: a `break` in every case, a `default` in every switch, and
	// `!= 0` in the tests of the masks.
	//
	// Evidence: the Chinese edition and the Traditional Chinese 2.2 call this function in 0x70d2e0,
	// so it costs 28 or 29 tuples more than without these forms, which make no code and bring 28.
	// Without any one of the three both copy the call. `long more` with the breaks and one
	// `default` fits as well, but not without a `default` (27), nor with two. The other programs
	// fit all that cost no more.
	VA(0x00709820, 0x6f0)
	inline unsigned short do_apply_lighting(unsigned short color, int light, bool is_odd_row, bool is_odd_column)
	{
		int const level_shift = 11;
		int const remainder_shift = level_shift - 2;

		light += 1 << (remainder_shift - 1);

		int remainder = (light >> remainder_shift) & 3;

		light >>= level_shift;
		switch (remainder)
		{
		case 1:
			light += is_odd_row & is_odd_column;
			break;
		case 2:
			light += (is_odd_row + is_odd_column) & 1;
			break;
		case 3:
			light += is_odd_row | is_odd_column;
			break;
		default:
			break;
		}

		if (light <= 16)
		{
			switch (light)
			{
			case 0:
				return k_black;
				break;
			case 1:
				return color - light_half(color) - light_4th(color) - light_8th(color) - light_16th(color);
				break;
			case 2:
				return color - light_half(color) - light_4th(color) - light_8th(color);
				break;
			case 3:
				return color - light_half(color) - light_4th(color) - light_16th(color);
				break;
			case 4:
				return color - light_half(color) - light_4th(color);
				break;
			case 5:
				return color - light_half(color) - light_8th(color) - light_16th(color);
				break;
			case 6:
				return color - light_half(color) - light_8th(color);
				break;
			case 7:
				return color - light_half(color) - light_16th(color);
				break;
			case 8:
				return color - light_half(color);
				break;
			case 9:
				return color - light_4th(color) - light_8th(color) - light_16th(color);
				break;
			case 10:
				return color - light_4th(color) - light_8th(color);
				break;
			case 11:
				return color - light_4th(color) - light_16th(color);
				break;
			case 12:
				return color - light_4th(color);
				break;
			case 13:
				return color - light_8th(color) - light_16th(color);
				break;
			case 14:
				return color - light_8th(color);
				break;
			case 15:
				return color - light_16th(color);
				break;
			case 16:
				return color;
			default:
				break;
			}
			return k_black;
		}

		int more;

		switch (light)
		{
		case 17:
			more = light_16th(color);
			break;
		case 18:
			more = light_8th(color);
			break;
		case 19:
			more = light_8th(color) + light_16th(color);
			break;
		case 20:
			more = light_4th(color);
			break;
		case 21:
			more = light_4th(color) + light_16th(color);
			break;
		case 22:
			more = light_4th(color) + light_8th(color);
			break;
		case 23:
			more = light_4th(color) + light_8th(color) + light_16th(color);
			break;
		case 24:
			more = light_half(color);
			break;
		case 25:
			more = light_half(color) + light_16th(color);
			break;
		case 26:
			more = light_half(color) + light_8th(color);
			break;
		case 27:
			more = light_half(color) + light_8th(color) + light_16th(color);
			break;
		case 28:
			more = light_half(color) + light_4th(color);
			break;
		case 29:
			more = light_half(color) + light_4th(color) + light_16th(color);
			break;
		case 30:
			more = light_half(color) + light_4th(color) + light_8th(color);
			break;
		case 31:
			more = light_half(color) + light_4th(color) + light_8th(color) + light_16th(color);
			break;
		case 32:
			more = color;
			break;
		default:
			break;
		}

		// The bit into which a color runs over is the lowest one of the next color. So the sum is
		// made without the lowest bits (l), a color that ran over (o) gets all of its bits, and the
		// lowest bits of the old color are put back. With five, six and five bits:
		//
		//     bit     16 15 14 13 12 11 10  9  8  7  6  5  4  3  2  1  0
		//     color    .  R  R  R  R  R  G  G  G  G  G  G  B  B  B  B  B
		//     l        .  .  .  .  .  #  .  .  .  .  .  #  .  .  .  .  #
		//     o        #  .  .  .  .  #  .  .  .  .  .  #  .  .  .  .  .
		int          low_bits = color & g_low_bit_mask;
		unsigned int result = color & g_inverted_low_bit_mask;

		result += more & g_inverted_low_bit_mask;
		if ((result & g_overflow_mask) == 0)
			return result | low_bits;
		if ((result & g_blue_overflow_mask) != 0)
		{
			result &= g_inverted_blue_overflow_mask;
			result |= g_blue_16_bit_mask;
		}
		if ((result & g_green_overflow_mask) != 0)
		{
			result &= g_inverted_green_overflow_mask;
			result |= g_green_16_bit_mask;
		}
		if ((result & g_red_overflow_mask) != 0)
		{
			result &= g_inverted_red_overflow_mask;
			result |= g_red_16_bit_mask;
		}
		return result | low_bits;
	}

	// Draws through a mask of four bits; see draw_adventure_tile for how a column is stretched.
	VA(0x00707a90, 0x18e0)
	void draw_adventure_tile_4_bit_mask(t_adventure_tile_texture const& source, unsigned short const* palette,
	                                    t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
	                                    t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light,
	                                    t_transition_mask const& mask)
	{
		assert(mask.get_bits() == 4);

		int left_y = pos.y - heights.left + 16;
		int top_y = pos.y - heights.top;
		int right_y = pos.y - heights.right + 16;
		int bottom_y = pos.y - heights.bottom + 32;

		t_screen_rect draw_rect;

		draw_rect.left = pos.x;
		draw_rect.top = top_y < left_y ? top_y : left_y;
		draw_rect.right = pos.x + 32;
		draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
		if (intersect(draw_rect, clip_rect))
		{
			draw_rect = intersection(draw_rect, clip_rect);

			int  start_column = draw_rect.left - pos.x;
			int  stop_column = draw_rect.right - pos.x;
			int  top_light_step = (light.top - light.left) / 32;
			int  bottom_light_step = (light.bottom - light.left) / 32;
			int  top_light = light.left + top_light_step * start_column;
			int  bottom_light = light.left + bottom_light_step * start_column;
			bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

			for (int column = start_column; column < stop_column; column++)
			{
				int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
				int stop_y = left_y + (bottom_y - left_y) * column / 32;
				int height = stop_y - start_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
				{
					int start_row = (32 - column - 1) / 2;
					int texture_height = 32 - start_row * 2 - 1;

					unsigned char const* source_ptr = source.get_column_ptr(column);
					unsigned char const* mask_ptr = mask.get_column(column);
					int                  mask_shift = 0;
					int                  light_step = (bottom_light - top_light) / height;
					int                  pixel_light = top_light;
					int                  count = *source_ptr++;
					bool                 is_transparent = true;
					int                  y;
					int                  remainder;

					if (start_y > draw_rect.top)
					{
						y = start_y;
						remainder = height;
					}
					else
					{
						y = draw_rect.top;

						int skipped = y - start_y;

						pixel_light += skipped * light_step;

						int source_skipped = skipped * texture_height / height;

						remainder = (source_skipped + 1) * height - skipped * texture_height;
						mask_ptr += source_skipped >> 1;
						if (source_skipped & 1)
						{
							mask_shift = k_mask_bits - mask_shift;
							if (mask_shift == 0)
								mask_ptr++;
						}
						while (true)
						{
							if (count > source_skipped)
							{
								if (!is_transparent)
									source_ptr += source_skipped;
								count -= source_skipped;
								break;
							}
							if (!is_transparent)
								source_ptr += count;
							source_skipped -= count;
							count = *source_ptr++;
							is_transparent = !is_transparent;
						}
					}

					bool            is_odd_row = ((y - pos.y) & 1) != 0;
					unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
					int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					int             row_count = row_stop - y;

					while (true)
					{
						if (is_transparent)
						{
							mask_ptr += count >> 1;
							if (count & 1)
							{
								mask_shift = k_mask_bits - mask_shift;
								if (mask_shift == 0)
									mask_ptr++;
							}
							remainder += count * height;
							if (remainder > height)
							{
								int rows = (remainder - height + texture_height - 1) / texture_height;

								if (rows > 0)
								{
									remainder -= rows * texture_height;
									dest_ptr = bitmap.advance_line(dest_ptr, rows);
									pixel_light += rows * light_step;
									is_odd_row = ((rows + is_odd_row) & 1) != 0;
									row_count -= rows;
								}
							}
						}
						else
						{
							for (int i = count; i > 0; i--)
							{
								while (remainder > 0)
								{
									*dest_ptr = alpha_blend16(*dest_ptr, do_apply_lighting(palette[*source_ptr], pixel_light, is_odd_row, is_odd_column),
									                          (*mask_ptr >> mask_shift) & 15);
									row_count--;
									if (row_count <= 0)
										break;
									dest_ptr = bitmap.advance_line(dest_ptr);
									pixel_light += light_step;
									is_odd_row = !is_odd_row;
									remainder -= texture_height;
								}
								if (row_count <= 0)
									break;
								source_ptr++;
								mask_shift = k_mask_bits - mask_shift;
								if (mask_shift == 0)
									mask_ptr++;
								remainder += height;
							}
						}
						if (row_count <= 0)
							break;
						count = *source_ptr++;
						is_transparent = !is_transparent;
					}
				}
				top_light += top_light_step;
				bottom_light += bottom_light_step;
				is_odd_column = !is_odd_column;
			}
		}

		draw_rect.left = pos.x + 32;
		draw_rect.top = top_y < right_y ? top_y : right_y;
		draw_rect.right = pos.x + 64;
		draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
		if (intersect(draw_rect, clip_rect))
		{
			draw_rect = intersection(draw_rect, clip_rect);

			int  start_column = draw_rect.left - pos.x - 32;
			int  stop_column = draw_rect.right - pos.x - 32;
			int  top_light_step = (light.right - light.top) / 32;
			int  bottom_light_step = (light.right - light.bottom) / 32;
			int  top_light = light.top + top_light_step * start_column;
			int  bottom_light = light.bottom + bottom_light_step * start_column;
			bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

			for (int column = start_column; column < stop_column; column++)
			{
				int start_y = top_y + (right_y - top_y) * column / 32;
				int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
				int height = stop_y - start_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
				{
					int start_row = column / 2;
					int texture_height = 32 - start_row * 2 - 1;

					unsigned char const* source_ptr = source.get_column_ptr(column + 32);
					unsigned char const* mask_ptr = mask.get_column(column + 32);
					int                  mask_shift = 0;
					int                  light_step = (bottom_light - top_light) / height;
					int                  pixel_light = top_light;
					int                  count = *source_ptr++;
					bool                 is_transparent = true;
					int                  y;
					int                  remainder;

					if (start_y > draw_rect.top)
					{
						y = start_y;
						remainder = height;
					}
					else
					{
						y = draw_rect.top;

						int skipped = y - start_y;

						pixel_light += skipped * light_step;

						int source_skipped = skipped * texture_height / height;

						remainder = (source_skipped + 1) * height - skipped * texture_height;
						mask_ptr += source_skipped >> 1;
						if (source_skipped & 1)
						{
							mask_shift = k_mask_bits - mask_shift;
							if (mask_shift == 0)
								mask_ptr++;
						}
						while (true)
						{
							if (count > source_skipped)
							{
								if (!is_transparent)
									source_ptr += source_skipped;
								count -= source_skipped;
								break;
							}
							if (!is_transparent)
								source_ptr += count;
							source_skipped -= count;
							count = *source_ptr++;
							is_transparent = !is_transparent;
						}
					}

					bool            is_odd_row = ((y - pos.y) & 1) != 0;
					unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
					int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					int             row_count = row_stop - y;

					while (true)
					{
						if (is_transparent)
						{
							mask_ptr += count >> 1;
							if (count & 1)
							{
								mask_shift = k_mask_bits - mask_shift;
								if (mask_shift == 0)
									mask_ptr++;
							}
							remainder += count * height;
							if (remainder > height)
							{
								int rows = (remainder - height + texture_height - 1) / texture_height;

								if (rows > 0)
								{
									remainder -= rows * texture_height;
									dest_ptr = bitmap.advance_line(dest_ptr, rows);
									pixel_light += rows * light_step;
									is_odd_row = ((rows + is_odd_row) & 1) != 0;
									row_count -= rows;
								}
							}
						}
						else
						{
							for (int i = count; i > 0; i--)
							{
								while (remainder > 0)
								{
									*dest_ptr = alpha_blend16(*dest_ptr, do_apply_lighting(palette[*source_ptr], pixel_light, is_odd_row, is_odd_column),
									                          (*mask_ptr >> mask_shift) & 15);
									row_count--;
									if (row_count <= 0)
										break;
									dest_ptr = bitmap.advance_line(dest_ptr);
									pixel_light += light_step;
									is_odd_row = !is_odd_row;
									remainder -= texture_height;
								}
								if (row_count <= 0)
									break;
								source_ptr++;
								mask_shift = k_mask_bits - mask_shift;
								if (mask_shift == 0)
									mask_ptr++;
								remainder += height;
							}
						}
						if (row_count <= 0)
							break;
						count = *source_ptr++;
						is_transparent = !is_transparent;
					}
				}
				top_light += top_light_step;
				bottom_light += bottom_light_step;
				is_odd_column = !is_odd_column;
			}
		}
	}

	// Tints the left half of a tile on the map, the right half or both: every pixel becomes
	// half the colour and half of what is there. The tile hangs between its four corners as
	// drawn above the masked draw_adventure_tile onto a bitmap. A column of a half runs from
	// the upper edge down to the lower one, is cut to clip_rect, and is left out if the lower
	// edge is not below the upper one there.
	VA(0x00709370, 0x3c1)
	void shade_adventure_tile_helper(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
	                                 t_screen_rect const& clip_rect, t_quad<int> const& heights, bool left, bool right)
	{
		assert(is_normalized(clip_rect));
		assert(left || right);
		unsigned short half_color = alpha_8(color);

		int left_y = pos.y - heights.left + 16;
		int top_y = pos.y - heights.top;
		int right_y = pos.y - heights.right + 16;
		int bottom_y = pos.y - heights.bottom + 32;

		t_screen_rect draw_rect;

		if (left)
		{
			draw_rect.left = pos.x;
			draw_rect.top = top_y < left_y ? top_y : left_y;
			draw_rect.right = pos.x + 32;
			draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
			if (intersect(draw_rect, clip_rect))
			{
				draw_rect = intersection(draw_rect, clip_rect);

				int start_column = draw_rect.left - pos.x;
				int stop_column = draw_rect.right - pos.x;

				for (int column = start_column; column < stop_column; column++)
				{
					int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
					int stop_y = left_y + (bottom_y - left_y) * column / 32;

					if (start_y < draw_rect.bottom && stop_y > draw_rect.top)
					{
						int height = stop_y - start_y;

						if (height > 0)
						{
							int             y = start_y > draw_rect.top ? start_y : draw_rect.top;
							unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;

							int row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
							int row_count = row_stop - y;

							while (row_count > 0)
							{
								*dest_ptr = alpha_8(*dest_ptr) + half_color;
								dest_ptr = bitmap.advance_line(dest_ptr);
								row_count--;
							}
						}
					}
				}
			}
		}
		if (right)
		{
			draw_rect.left = pos.x + 32;
			draw_rect.top = top_y < right_y ? top_y : right_y;
			draw_rect.right = pos.x + 64;
			draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
			if (intersect(draw_rect, clip_rect))
			{
				draw_rect = intersection(draw_rect, clip_rect);

				int start_column = draw_rect.left - pos.x - 32;
				int stop_column = draw_rect.right - pos.x - 32;

				for (int column = start_column; column < stop_column; column++)
				{
					int start_y = top_y + (right_y - top_y) * column / 32;
					int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;

					if (start_y < draw_rect.bottom && stop_y > draw_rect.top)
					{
						int height = stop_y - start_y;

						if (height > 0)
						{
							int             y = start_y > draw_rect.top ? start_y : draw_rect.top;
							unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;

							int row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
							int row_count = row_stop - y;

							while (row_count > 0)
							{
								*dest_ptr = alpha_8(*dest_ptr) + half_color;
								dest_ptr = bitmap.advance_line(dest_ptr);
								row_count--;
							}
						}
					}
				}
			}
		}
	}

	inline unsigned char alpha_half(unsigned char alpha)
	{
		return alpha >> 1;
	}

	inline unsigned char alpha_4th(unsigned char alpha)
	{
		return alpha >> 2;
	}

	inline unsigned char alpha_8th(unsigned char alpha)
	{
		return alpha >> 3;
	}

	// Mixes an opacity into another one, by the 4 bits of a mask; 15 covers it.
	inline unsigned char alpha_blend_alpha(unsigned char background, unsigned char alpha, unsigned int opacity)
	{
		switch (opacity)
		{
			case 0:
				return background;
			case 2:
				return background - alpha_8th(background) + alpha_8th(alpha);
			case 4:
				return background - alpha_4th(background) + alpha_4th(alpha);
			case 8:
				return background - alpha_half(background) + alpha_half(alpha);
			case 11:
				return alpha - alpha_4th(alpha) + alpha_4th(background);
			case 13:
				return alpha - alpha_8th(alpha) + alpha_8th(background);
			case 1:
			case 3:
			case 5:
			case 6:
			case 7:
			{
				unsigned int background_opacity = 16 - opacity;

				return (background * background_opacity + alpha * opacity) >> 4;
			}
			case 9:
			case 10:
			case 12:
			case 14:
			{
				opacity++;

				unsigned int background_opacity = 16 - opacity;

				return (background * background_opacity + alpha * opacity) >> 4;
			}
			case 15:
				return alpha;
			default:
				assert(false);
				break;
		}
		return alpha;
	}
}

VA(0x00709740, 0x6e)
t_composite_tile_texture::t_column_offset_array& t_composite_tile_texture::get_column_offset_array()
{
	DATA_AT(0x00a6ccd8)
	static bool is_first_call = true;
	DATA_AT(0x00aba4ec)
	static int column_offset_array[k_adventure_tile_width];

	if (is_first_call)
	{
		int offset = 0;
		int column = 0;
		int height = 1;

		for (; column < k_adventure_tile_width / 2; column += 2, height += 2)
		{
			for (int i = 0; i < 2; i++)
			{
				column_offset_array[column + i] = offset;
				offset += height;
			}
		}
		for (height = k_adventure_tile_height - 1; column < k_adventure_tile_width; column += 2, height -= 2)
		{
			for (int i = 0; i < 2; i++)
			{
				column_offset_array[column + i] = offset;
				offset += height;
			}
		}
		is_first_call = false;
	}
	return column_offset_array;
}

static int const k_first_data_size = 1024; // the list grows

VA(0x007097b0, 0x41)
t_composite_tile_texture::t_composite_tile_texture()
	: m_data(k_first_data_size)
{
}

// Dead in retail (never called).
void t_composite_transition_mask::exclude(t_transition_mask const& mask)
{
	assert(mask.get_bits() == 1);
	for (int i = 0; i < k_adventure_tile_width; i++)
		m_columns[i] &= ~mask.get_column_mask(i);
}

// Dead in retail (never called).
t_composite_transition_mask& t_composite_transition_mask::operator|=(t_transition_mask const& mask)
{
	assert(mask.get_bits() == 1);
	for (int i = 0; i < k_adventure_tile_width; i++)
		m_columns[i] |= mask.get_column_mask(i);
	return *this;
}

// Dead in retail (never called).
t_composite_transition_mask& t_composite_transition_mask::operator&=(t_transition_mask const& mask)
{
	assert(mask.get_bits() == 1);
	for (int i = 0; i < k_adventure_tile_width; i++)
		m_columns[i] &= mask.get_column_mask(i);
	return *this;
}

VA(0x00709800, 0x1d)
unsigned short apply_lighting(unsigned short color, int light, bool is_odd_row, bool is_odd_column)
{
	return do_apply_lighting(color, light, is_odd_row, is_odd_column);
}

VA(0x00709f10, 0x158)
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_composite_tile_texture& dest, int start_column, int stop_column)
{
	assert(start_column >= 0 && start_column < k_adventure_tile_width);
	assert(stop_column >= 0 && stop_column <= k_adventure_tile_width);
	assert(start_column <= stop_column);
	for (int column = start_column; column < stop_column; column++)
	{
		int start_row;

		if (column < 32)
			start_row = 31 - column;
		else
			start_row = column - 32;
		start_row /= 2;

		int height = 31 - start_row;

		height -= start_row;

		unsigned char const* source_ptr = source.get_column_ptr(column);
		unsigned short*      dest_ptr = dest.get_column_ptr(column);
		int                  count = *source_ptr++;
		bool                 is_transparent = true;

		while (true)
		{
			if (count > height)
				count = height;
			if (is_transparent)
				dest_ptr += count;
			else
			{
				int i = 0;

				while (i < count)
				{
					*dest_ptr++ = palette[*source_ptr++];
					i++;
				}
			}
			height -= count;
			if (height <= 0)
				break;
			count = *source_ptr++;
			is_transparent = !is_transparent;
		}
	}
}

// Copies the flat tile of a terrain into a composite tile where a transition mask allows it. A
// mask of four bits a pixel goes to the blending variant. With one bit a pixel the mask word of
// a column is shifted down along with the rows, bit 0 being the first row of that column and
// not of the tile, and the column ends as soon as no bit is left. The texture of a column is a
// list of runs, transparent and opaque in turns and transparent first; a transparent run moves
// on in the destination and in the mask without drawing.
//
//      column 0            31 32            63
//                            ##                     row  0: columns 30 to 33
//                       ############                row  5
//                  ######################           row 10
//             ################################      row 15: all 64 columns
//                  ######################           row 20
//                       ############                row 25
//                            ##                     row 30
//
// A column is walked downwards from its first row. Two columns next to each other, an even one
// and the odd one after it, share that row and the number of rows.
VA(0x0070a070, 0x203)
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_composite_tile_texture& dest, int start_column, int stop_column, t_transition_mask const& mask)
{
	assert(start_column >= 0 && start_column < k_adventure_tile_width);
	assert(stop_column >= 0 && stop_column <= k_adventure_tile_width);
	assert(start_column <= stop_column);
	if (mask.get_bits() != 1)
	{
		draw_adventure_tile_4_bit_mask(source, palette, dest, start_column, stop_column, mask);
		return;
	}
	for (int column = start_column; column < stop_column; column++)
	{
		unsigned long column_mask = mask.get_column_mask(column);

		if (column_mask == 0)
			continue;

		int start_row;

		if (column < 32)
			start_row = 31 - column;
		else
			start_row = column - 32;
		start_row /= 2;

		int height = 31 - start_row;

		height -= start_row;

		unsigned char const* source_ptr = source.get_column_ptr(column);
		unsigned short*      dest_ptr = dest.get_column_ptr(column);
		int                  count = *source_ptr++;
		bool                 is_transparent = true;

		while (true)
		{
			if (count > height)
				count = height;
			if (is_transparent)
			{
				dest_ptr += count;
				column_mask >>= count;
			}
			else
			{
				int i = count;

				while (i > 0)
				{
					if (column_mask & 1)
						*dest_ptr = palette[*source_ptr];
					dest_ptr++;
					source_ptr++;
					column_mask >>= 1;
					i--;
				}
			}
			if (column_mask == 0)
				break;
			height -= count;
			if (height <= 0)
				break;
			count = *source_ptr++;
			is_transparent = !is_transparent;
		}
	}
}

// Evidence: the row is halved in each branch. With `start_row /= 2` behind them Complete's code is
// the same, but the campaign editor and the games 1.0 and 1.1, compiled with /Gr, load column in
// front of mask behind the loops of get_column_offset_array, which that text does not give. The
// spelling with 32, as in the functions below, has the size and the calls of the debug build.
// 0x7077e0 is written alike: nothing there tells the two texts apart. The three functions with a
// palette have the debug build's size only with `start_row /= 2`.
VA(0x0070a280, 0x247)
void draw_adventure_tile(t_composite_tile_texture const& source, t_composite_tile_texture& dest, int start_column,
                         int stop_column, t_transition_mask const& mask)
{
	assert(start_column >= 0 && start_column < k_adventure_tile_width);
	assert(stop_column >= 0 && stop_column <= k_adventure_tile_width);
	assert(start_column <= stop_column);
	if (mask.get_bits() != 1)
	{
		draw_adventure_tile_4_bit_mask(source, dest, start_column, stop_column, mask);
		return;
	}
	for (int column = start_column; column < stop_column; column++)
	{
		unsigned long column_mask = mask.get_column_mask(column);

		if (column_mask == 0)
			continue;

		int start_row;

		if (column < 32)
			start_row = (32 - column - 1) / 2;
		else
			start_row = (column - 32) / 2;

		int height = 32 - start_row * 2 - 1;

		unsigned short const* source_ptr = source.get_column_ptr(column);
		unsigned short*       dest_ptr = dest.get_column_ptr(column);

		while (height > 1)
		{
			if (column_mask & 1)
				*dest_ptr = *source_ptr;
			dest_ptr++;
			source_ptr++;
			if (column_mask & 2)
				*dest_ptr = *source_ptr;
			dest_ptr++;
			source_ptr++;
			column_mask >>= 2;
			if (column_mask == 0)
				break;
			height -= 2;
		}
		if (height > 0 && column_mask != 0)
			*dest_ptr = *source_ptr;
	}
}

// The tile hangs between its four corners. Each half goes column by column: a line between two
// corners gives the first row, another one the last, and the texture is stretched or pressed to
// fit, a pixel of it at a time. The light runs along.
//
//          top                 start_y of a column lies on the upper edge,
//         /   \                stop_y on the lower one. The remainder says how
//     left     right           much of the texture is left for a row: the
//         \   /                texture goes on while it is not above 0.
//         bottom
VA(0x0070a4d0, 0x1644)
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light)
{
	assert(is_normalized(clip_rect));

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x;
		int  stop_column = draw_rect.right - pos.x;
		int  top_light_step = (light.top - light.left) / 32;
		int  bottom_light_step = (light.bottom - light.left) / 32;
		int  top_light = light.left + top_light_step * start_column;
		int  bottom_light = light.left + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
			int stop_y = left_y + (bottom_y - left_y) * column / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = (32 - column - 1) / 2;
				int texture_height = 32 - start_row * 2 - 1;

				unsigned char const* source_ptr = source.get_column_ptr(column);
				int                  light_step = (bottom_light - top_light) / height;
				int                  pixel_light = top_light;
				int                  count = *source_ptr++;
				bool                 is_transparent = true;
				int                  y;
				int                  remainder;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					remainder = height;
				}
				else
				{
					y = draw_rect.top;

					int skipped = y - start_y;

					pixel_light += skipped * light_step;

					int source_skipped = skipped * texture_height / height;

					remainder = (source_skipped + 1) * height - skipped * texture_height;
					while (true)
					{
						if (count > source_skipped)
						{
							if (!is_transparent)
								source_ptr += source_skipped;
							count -= source_skipped;
							break;
						}
						if (!is_transparent)
							source_ptr += count;
						source_skipped -= count;
						count = *source_ptr++;
						is_transparent = !is_transparent;
					}
				}

				// Retail bug: the rows count from the top of what is drawn, not from the position
				// of the tile as in the right half. The pattern of two mixed lights shifts by a row
				// when that top lies an odd number of rows from the position.
				bool            is_odd_row = ((y - draw_rect.top) & 1) != 0;
				unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
				int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int             row_count = row_stop - y;

				while (true)
				{
					if (is_transparent)
					{
						remainder += count * height;
						if (remainder > height)
						{
							int rows = (remainder - height + texture_height - 1) / texture_height;

							if (rows > 0)
							{
								remainder -= rows * texture_height;
								dest_ptr = bitmap.advance_line(dest_ptr, rows);
								pixel_light += rows * light_step;
								is_odd_row = ((rows + is_odd_row) & 1) != 0;
								row_count -= rows;
							}
						}
					}
					else
					{
						for (int i = count; i > 0; i--)
						{
							while (remainder > 0)
							{
								*dest_ptr = do_apply_lighting(palette[*source_ptr], pixel_light, is_odd_row, is_odd_column);
								row_count--;
								if (row_count <= 0)
									break;
								dest_ptr = bitmap.advance_line(dest_ptr);
								pixel_light += light_step;
								is_odd_row = !is_odd_row;
								remainder -= texture_height;
							}
							if (row_count <= 0)
								break;
							source_ptr++;
							remainder += height;
						}
					}
					if (row_count <= 0)
						break;
					count = *source_ptr++;
					is_transparent = !is_transparent;
				}
			}
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x - 32;
		int  stop_column = draw_rect.right - pos.x - 32;
		int  top_light_step = (light.right - light.top) / 32;
		int  bottom_light_step = (light.right - light.bottom) / 32;
		int  top_light = light.top + top_light_step * start_column;
		int  bottom_light = light.bottom + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (right_y - top_y) * column / 32;
			int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = column / 2;
				int texture_height = 32 - start_row * 2 - 1;

				unsigned char const* source_ptr = source.get_column_ptr(column + 32);
				int                  light_step = (bottom_light - top_light) / height;
				int                  pixel_light = top_light;
				int                  count = *source_ptr++;
				bool                 is_transparent = true;
				int                  y;
				int                  remainder;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					remainder = height;
				}
				else
				{
					y = draw_rect.top;

					int skipped = y - start_y;

					pixel_light += skipped * light_step;

					int source_skipped = skipped * texture_height / height;

					remainder = (source_skipped + 1) * height - skipped * texture_height;
					while (true)
					{
						if (count > source_skipped)
						{
							if (!is_transparent)
								source_ptr += source_skipped;
							count -= source_skipped;
							break;
						}
						if (!is_transparent)
							source_ptr += count;
						source_skipped -= count;
						count = *source_ptr++;
						is_transparent = !is_transparent;
					}
				}

				bool            is_odd_row = ((y - pos.y) & 1) != 0;
				unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
				int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int             row_count = row_stop - y;

				while (true)
				{
					if (is_transparent)
					{
						remainder += count * height;
						if (remainder > height)
						{
							int rows = (remainder - height + texture_height - 1) / texture_height;

							if (rows > 0)
							{
								remainder -= rows * texture_height;
								dest_ptr = bitmap.advance_line(dest_ptr, rows);
								pixel_light += rows * light_step;
								is_odd_row = ((rows + is_odd_row) & 1) != 0;
								row_count -= rows;
							}
						}
					}
					else
					{
						for (int i = count; i > 0; i--)
						{
							while (remainder > 0)
							{
								*dest_ptr = do_apply_lighting(palette[*source_ptr], pixel_light, is_odd_row, is_odd_column);
								row_count--;
								if (row_count <= 0)
									break;
								dest_ptr = bitmap.advance_line(dest_ptr);
								pixel_light += light_step;
								is_odd_row = !is_odd_row;
								remainder -= texture_height;
							}
							if (row_count <= 0)
								break;
							source_ptr++;
							remainder += height;
						}
					}
					if (row_count <= 0)
						break;
					count = *source_ptr++;
					is_transparent = !is_transparent;
				}
			}
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}
}

// Draws the tile of a terrain on the map through a transition mask of one bit a pixel; a mask
// of four bits goes to the blending variant. The tile hangs between its four corners, and each
// column of the texture is stretched or pressed to the rows that column has on the screen. The
// mask belongs to the texture and not to the screen: its bits move on with the pixels of the
// texture, a column without bits is skipped, and one ends when no bit is left. The light is
// carried along the upper and the lower edge and from one to the other down each column.
//
//                       top
//                       /|\
//     +---------------/--|--\---------------+
//     |             /#   |    \             |
//     |    left   /  #   |      \   right   |
//     |           \  #   |      /           |
//     |             \#   |    /             |
//     +---------------\--|--/---------------+
//                       \|/
//                      bottom
//             pos.x     + 32     + 64
//
// The y of a corner is pos.y less its height, with 16 more for left and right and 32 more for
// bottom. `#` is one column: it runs from start_y on the upper edge to stop_y on the lower edge
// and is left out when stop_y is not below start_y. `|` parts the two halves of 32 columns,
// which are clipped and walked one after the other. The box is clip_rect: a column that begins
// above it starts at the top of the box, and the pixels of the texture that fall above are
// passed over.
VA(0x0070bb20, 0x17b8)
void draw_adventure_tile(t_adventure_tile_texture const& source, unsigned short const* palette,
                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light,
                         t_transition_mask const& mask)
{
	assert(is_normalized(clip_rect));

	if (mask.get_bits() != 1)
	{
		draw_adventure_tile_4_bit_mask(source, palette, bitmap, pos, clip_rect, heights, light, mask);
		return;
	}

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x;
		int  stop_column = draw_rect.right - pos.x;
		int  top_light_step = (light.top - light.left) / 32;
		int  bottom_light_step = (light.bottom - light.left) / 32;
		int  top_light = light.left + top_light_step * start_column;
		int  bottom_light = light.left + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			unsigned long column_mask = mask.get_column_mask(column);

			if (column_mask != 0)
			{
				int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
				int stop_y = left_y + (bottom_y - left_y) * column / 32;
				int height = stop_y - start_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
				{
					int start_row = (32 - column - 1) / 2;
					int texture_height = 32 - start_row * 2 - 1;

					unsigned char const* source_ptr = source.get_column_ptr(column);
					bool                 is_transparent = true;
					int                  light_step = (bottom_light - top_light) / height;
					int                  pixel_light = top_light;
					int                  count = *source_ptr++;
					int                  y;
					int                  remainder;

					if (start_y > draw_rect.top)
					{
						y = start_y;
						remainder = height;
					}
					else
					{
						y = draw_rect.top;

						int skipped = y - start_y;

						pixel_light += skipped * light_step;

						int source_skipped = skipped * texture_height / height;

						column_mask >>= source_skipped;
						if (column_mask == 0)
							goto next_left_column;
						remainder = (source_skipped + 1) * height - skipped * texture_height;
						while (true)
						{
							if (count > source_skipped)
							{
								if (!is_transparent)
									source_ptr += source_skipped;
								count -= source_skipped;
								break;
							}
							if (!is_transparent)
								source_ptr += count;
							source_skipped -= count;
							count = *source_ptr++;
							is_transparent = !is_transparent;
						}
					}

					bool            is_odd_row = ((y - pos.y) & 1) != 0;
					unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
					int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					int             row_count = row_stop - y;

					while (true)
					{
						if (is_transparent)
						{
							column_mask >>= count;
							remainder += count * height;
							if (remainder > height)
							{
								int rows = (remainder - height + texture_height - 1) / texture_height;

								if (rows > 0)
								{
									remainder -= rows * texture_height;
									dest_ptr = bitmap.advance_line(dest_ptr, rows);
									pixel_light += rows * light_step;
									is_odd_row = ((rows + is_odd_row) & 1) != 0;
									row_count -= rows;
								}
							}
						}
						else
						{
							for (int i = count; i > 0; i--)
							{
								while (remainder > 0)
								{
									if (column_mask & 1)
										*dest_ptr = do_apply_lighting(palette[*source_ptr], pixel_light, is_odd_row, is_odd_column);
									row_count--;
									if (row_count <= 0)
										break;
									dest_ptr = bitmap.advance_line(dest_ptr);
									pixel_light += light_step;
									is_odd_row = !is_odd_row;
									remainder -= texture_height;
								}
								if (row_count <= 0)
									break;
								source_ptr++;
								column_mask >>= 1;
								remainder += height;
							}
						}
						if (row_count <= 0 || column_mask == 0)
							break;
						count = *source_ptr++;
						is_transparent = !is_transparent;
					}
				}
			}

		next_left_column:
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x - 32;
		int  stop_column = draw_rect.right - pos.x - 32;
		int  top_light_step = (light.right - light.top) / 32;
		int  bottom_light_step = (light.right - light.bottom) / 32;
		int  top_light = light.top + top_light_step * start_column;
		int  bottom_light = light.bottom + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			unsigned long column_mask = mask.get_column_mask(column + 32);

			if (column_mask != 0)
			{
				int start_y = top_y + (right_y - top_y) * column / 32;
				int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
				int height = stop_y - start_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
				{
					int start_row = column / 2;
					int texture_height = 32 - start_row * 2 - 1;

					unsigned char const* source_ptr = source.get_column_ptr(column + 32);
					bool                 is_transparent = true;
					int                  light_step = (bottom_light - top_light) / height;
					int                  pixel_light = top_light;
					int                  count = *source_ptr++;
					int                  y;
					int                  remainder;

					if (start_y > draw_rect.top)
					{
						y = start_y;
						remainder = height;
					}
					else
					{
						y = draw_rect.top;

						int skipped = y - start_y;

						pixel_light += skipped * light_step;

						int source_skipped = skipped * texture_height / height;

						column_mask >>= source_skipped;
						if (column_mask == 0)
							goto next_right_column;
						remainder = (source_skipped + 1) * height - skipped * texture_height;
						while (true)
						{
							if (count > source_skipped)
							{
								if (!is_transparent)
									source_ptr += source_skipped;
								count -= source_skipped;
								break;
							}
							if (!is_transparent)
								source_ptr += count;
							source_skipped -= count;
							count = *source_ptr++;
							is_transparent = !is_transparent;
						}
					}

					bool            is_odd_row = ((y - pos.y) & 1) != 0;
					unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
					int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					int             row_count = row_stop - y;

					while (true)
					{
						if (is_transparent)
						{
							column_mask >>= count;
							remainder += count * height;
							if (remainder > height)
							{
								int rows = (remainder - height + texture_height - 1) / texture_height;

								if (rows > 0)
								{
									remainder -= rows * texture_height;
									dest_ptr = bitmap.advance_line(dest_ptr, rows);
									pixel_light += rows * light_step;
									is_odd_row = ((rows + is_odd_row) & 1) != 0;
									row_count -= rows;
								}
							}
						}
						else
						{
							for (int i = count; i > 0; i--)
							{
								while (remainder > 0)
								{
									if (column_mask & 1)
										*dest_ptr = do_apply_lighting(palette[*source_ptr], pixel_light, is_odd_row, is_odd_column);
									row_count--;
									if (row_count <= 0)
										break;
									dest_ptr = bitmap.advance_line(dest_ptr);
									pixel_light += light_step;
									is_odd_row = !is_odd_row;
									remainder -= texture_height;
								}
								if (row_count <= 0)
									break;
								source_ptr++;
								column_mask >>= 1;
								remainder += height;
							}
						}
						if (row_count <= 0 || column_mask == 0)
							break;
						count = *source_ptr++;
						is_transparent = !is_transparent;
					}
				}
			}

		next_right_column:
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}
}

// Blends a composite tile onto the map through a mask of four bits a pixel, in the shape drawn
// above the variant that takes a palette and a mask of one bit. A composite tile has every
// pixel of the diamond, so a column has no runs: after each row of the screen the texture and
// the mask move on by as many pixels as the stretch asks, the mask a nibble at a time, the low
// one of a byte first. A pixel is lit first and then mixed into what the map holds, 15 covering
// it. The depth of the mask is not looked at: one of one bit a pixel would be read as nibbles
// as well.
VA(0x0070d2e0, 0x15d8)
void draw_adventure_tile(t_composite_tile_texture const& source,
                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light,
                         t_transition_mask const& mask)
{
	assert(is_normalized(clip_rect));

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x;
		int  stop_column = draw_rect.right - pos.x;
		int  top_light_step = (light.top - light.left) / 32;
		int  bottom_light_step = (light.bottom - light.left) / 32;
		int  top_light = light.left + top_light_step * start_column;
		int  bottom_light = light.left + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
			int stop_y = left_y + (bottom_y - left_y) * column / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = (32 - column - 1) / 2;
				int texture_height = 32 - start_row * 2 - 1;

				unsigned short const* source_ptr = source.get_column_ptr(column);
				unsigned char const*  mask_ptr = mask.get_column(column);
				int                   mask_shift = 0;
				int                   light_step = (bottom_light - top_light) / height;
				int                   pixel_light = top_light;
				int                   y;
				int                   remainder;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					remainder = 0;
				}
				else
				{
					y = draw_rect.top;

					int skipped = y - start_y;

					pixel_light += skipped * light_step;

					remainder = skipped * texture_height;

					int source_skipped = remainder / height;

					remainder %= height;
					source_ptr += source_skipped;
					mask_ptr += source_skipped >> 1;
					if (source_skipped & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}

				bool            is_odd_row = ((y - pos.y) & 1) != 0;
				unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
				int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int             row_count = row_stop - y;

				while (true)
				{
					*dest_ptr = alpha_blend16(*dest_ptr, do_apply_lighting(*source_ptr, pixel_light, is_odd_row, is_odd_column),
					                          (*mask_ptr >> mask_shift) & 15);
					row_count--;
					if (row_count <= 0)
						break;
					dest_ptr = bitmap.advance_line(dest_ptr);
					pixel_light += light_step;
					is_odd_row = !is_odd_row;
					remainder += texture_height;
					while (remainder >= height)
					{
						source_ptr++;
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
						remainder -= height;
					}
				}
			}
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x - 32;
		int  stop_column = draw_rect.right - pos.x - 32;
		int  top_light_step = (light.right - light.top) / 32;
		int  bottom_light_step = (light.right - light.bottom) / 32;
		int  top_light = light.top + top_light_step * start_column;
		int  bottom_light = light.bottom + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (right_y - top_y) * column / 32;
			int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = column / 2;
				int texture_height = 32 - start_row * 2 - 1;

				unsigned short const* source_ptr = source.get_column_ptr(column + 32);
				unsigned char const*  mask_ptr = mask.get_column(column + 32);
				int                   mask_shift = 0;
				int                   light_step = (bottom_light - top_light) / height;
				int                   pixel_light = top_light;
				int                   y;
				int                   remainder;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					remainder = 0;
				}
				else
				{
					y = draw_rect.top;

					int skipped = y - start_y;

					pixel_light += skipped * light_step;

					remainder = skipped * texture_height;

					int source_skipped = remainder / height;

					remainder %= height;
					source_ptr += source_skipped;
					mask_ptr += source_skipped >> 1;
					if (source_skipped & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}

				bool            is_odd_row = ((y - pos.y) & 1) != 0;
				unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
				int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int             row_count = row_stop - y;

				while (true)
				{
					*dest_ptr = alpha_blend16(*dest_ptr, do_apply_lighting(*source_ptr, pixel_light, is_odd_row, is_odd_column),
					                          (*mask_ptr >> mask_shift) & 15);
					row_count--;
					if (row_count <= 0)
						break;
					dest_ptr = bitmap.advance_line(dest_ptr);
					pixel_light += light_step;
					is_odd_row = !is_odd_row;
					remainder += texture_height;
					while (remainder >= height)
					{
						source_ptr++;
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
						remainder -= height;
					}
				}
			}
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}
}

// Draws a composite tile onto the map where the composite mask has a bit, in the shape drawn
// above the variant that takes a palette and a transition mask of one bit. Nothing is blended:
// a pixel of the tile is lit and written, or the map keeps what it has. As there, the bits of a
// column move on with the pixels of the texture and not with the rows of the screen, a column
// without bits is skipped and one ends when no bit is left.
VA(0x0070e8c0, 0x1430)
void draw_adventure_tile(t_composite_tile_texture const& source,
                         t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                         t_screen_rect const& clip_rect, t_quad<int> const& heights, t_quad<int> const& light,
                         t_composite_transition_mask const& mask)
{
	assert(is_normalized(clip_rect));

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x;
		int  stop_column = draw_rect.right - pos.x;
		int  top_light_step = (light.top - light.left) / 32;
		int  bottom_light_step = (light.bottom - light.left) / 32;
		int  top_light = light.left + top_light_step * start_column;
		int  bottom_light = light.left + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			unsigned long column_mask = mask.get_column_mask(column);

			if (column_mask != 0)
			{
				int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
				int stop_y = left_y + (bottom_y - left_y) * column / 32;
				int height = stop_y - start_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
				{
					int start_row = (32 - column - 1) / 2;
					int texture_height = 32 - start_row * 2 - 1;

					unsigned short const* source_ptr = source.get_column_ptr(column);
					int                   light_step = (bottom_light - top_light) / height;
					int                   pixel_light = top_light;
					int                   y;
					int                   remainder;

					if (start_y > draw_rect.top)
					{
						y = start_y;
						remainder = 0;
					}
					else
					{
						y = draw_rect.top;

						int skipped = y - start_y;

						pixel_light += skipped * light_step;

						remainder = skipped * texture_height;

						int source_skipped = remainder / height;

						column_mask >>= source_skipped;
						if (column_mask == 0)
							goto next_left_column;
						remainder %= height;
						source_ptr += source_skipped;
					}

					bool            is_odd_row = ((y - pos.y) & 1) != 0;
					unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
					int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					int             row_count = row_stop - y;

					while (true)
					{
						if (column_mask & 1)
							*dest_ptr = do_apply_lighting(*source_ptr, pixel_light, is_odd_row, is_odd_column);
						row_count--;
						if (row_count <= 0)
							break;
						dest_ptr = bitmap.advance_line(dest_ptr);
						pixel_light += light_step;
						is_odd_row = !is_odd_row;
						remainder += texture_height;
						while (remainder >= height)
						{
							source_ptr++;
							column_mask >>= 1;
							remainder -= height;
						}
						if (column_mask == 0)
							break;
					}
				}
			}

		next_left_column:
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int  start_column = draw_rect.left - pos.x - 32;
		int  stop_column = draw_rect.right - pos.x - 32;
		int  top_light_step = (light.right - light.top) / 32;
		int  bottom_light_step = (light.right - light.bottom) / 32;
		int  top_light = light.top + top_light_step * start_column;
		int  bottom_light = light.bottom + bottom_light_step * start_column;
		bool is_odd_column = ((draw_rect.left - pos.x) & 1) != 0;

		for (int column = start_column; column < stop_column; column++)
		{
			unsigned long column_mask = mask.get_column_mask(column + 32);

			if (column_mask != 0)
			{
				int start_y = top_y + (right_y - top_y) * column / 32;
				int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
				int height = stop_y - start_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
				{
					int start_row = column / 2;
					int texture_height = 32 - start_row * 2 - 1;

					unsigned short const* source_ptr = source.get_column_ptr(column + 32);
					int                   light_step = (bottom_light - top_light) / height;
					int                   pixel_light = top_light;
					int                   y;
					int                   remainder;

					if (start_y > draw_rect.top)
					{
						y = start_y;
						remainder = 0;
					}
					else
					{
						y = draw_rect.top;

						int skipped = y - start_y;

						pixel_light += skipped * light_step;

						remainder = skipped * texture_height;

						int source_skipped = remainder / height;

						column_mask >>= source_skipped;
						if (column_mask == 0)
							goto next_right_column;
						remainder %= height;
						source_ptr += source_skipped;
					}

					bool            is_odd_row = ((y - pos.y) & 1) != 0;
					unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
					int             row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
					int             row_count = row_stop - y;

					while (true)
					{
						if (column_mask & 1)
							*dest_ptr = do_apply_lighting(*source_ptr, pixel_light, is_odd_row, is_odd_column);
						row_count--;
						if (row_count <= 0)
							break;
						dest_ptr = bitmap.advance_line(dest_ptr);
						pixel_light += light_step;
						is_odd_row = !is_odd_row;
						remainder += texture_height;
						while (remainder >= height)
						{
							source_ptr++;
							column_mask >>= 1;
							remainder -= height;
						}
						if (column_mask == 0)
							break;
					}
				}
			}

		next_right_column:
			top_light += top_light_step;
			bottom_light += bottom_light_step;
			is_odd_column = !is_odd_column;
		}
	}
}

// Writes the opacity of the darkness for one tile into the map of opacities, for the first
// transition of that tile: every pixel becomes `background`, the tile's own opacity, mixed with
// `alpha` by the four bits of the mask, 15 giving `alpha` alone, and what the bitmap held before
// is lost. The tile has the shape drawn above the masked draw_adventure_tile onto a bitmap, and
// the mask is stretched down a column as a texture is there; no light and no parity of rows
// take part.
VA(0x0070fcf0, 0x748)
void fill_adventure_tile_alpha_mask(unsigned char alpha, unsigned char background, t_abstract_bitmap<unsigned char>& bitmap,
                                    t_screen_point const& pos, t_screen_rect const& clip_rect,
                                    t_quad<int> const& heights, t_transition_mask const& mask)
{
	assert(is_normalized(clip_rect));
	assert(mask.get_bits() == 4);

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int start_column = draw_rect.left - pos.x;
		int stop_column = draw_rect.right - pos.x;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
			int stop_y = left_y + (bottom_y - left_y) * column / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = (32 - column - 1) / 2;
				int mask_height = 32 - start_row * 2 - 1;

				unsigned char const* mask_ptr = mask.get_column(column);
				int                  mask_shift = 0;
				int                  y;
				int                  surplus;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					surplus = 0;
				}
				else
				{
					y = draw_rect.top;

					int rows = y - start_y;

					surplus = rows * mask_height;

					int skipped = surplus / height;

					surplus %= height;
					mask_ptr += skipped >> 1;
					if (skipped & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}

				unsigned char* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
				int            row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int            row_count = row_stop - y;

				while (true)
				{
					*dest_ptr = alpha_blend_alpha(background, alpha, (*mask_ptr >> mask_shift) & 15);
					row_count--;
					if (row_count <= 0)
						break;
					dest_ptr = bitmap.advance_line(dest_ptr);
					surplus += mask_height;
					while (surplus >= height)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
						surplus -= height;
					}
				}
			}
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int start_column = draw_rect.left - pos.x - 32;
		int stop_column = draw_rect.right - pos.x - 32;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (right_y - top_y) * column / 32;
			int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = column / 2;
				int mask_height = 32 - start_row * 2 - 1;

				unsigned char const* mask_ptr = mask.get_column(column + 32);
				int                  mask_shift = 0;
				int                  y;
				int                  surplus;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					surplus = 0;
				}
				else
				{
					y = draw_rect.top;

					int rows = y - start_y;

					surplus = rows * mask_height;

					int skipped = surplus / height;

					surplus %= height;
					mask_ptr += skipped >> 1;
					if (skipped & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}

				unsigned char* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
				int            row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int            row_count = row_stop - y;

				while (true)
				{
					*dest_ptr = alpha_blend_alpha(background, alpha, (*mask_ptr >> mask_shift) & 15);
					row_count--;
					if (row_count <= 0)
						break;
					dest_ptr = bitmap.advance_line(dest_ptr);
					surplus += mask_height;
					while (surplus >= height)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
						surplus -= height;
					}
				}
			}
		}
	}
}

// The further transitions of a tile's darkness: as fill_adventure_tile_alpha_mask, with the
// same walk over the same shape, but each pixel of the mask mixes the opacity into what the
// bitmap already holds there, so the transitions pile up in the order they are given.
VA(0x00710440, 0x710)
void compose_adventure_tile_alpha_mask(unsigned char alpha, t_abstract_bitmap<unsigned char>& bitmap,
                                       t_screen_point const& pos, t_screen_rect const& clip_rect,
                                       t_quad<int> const& heights, t_transition_mask const& mask)
{
	assert(is_normalized(clip_rect));
	assert(mask.get_bits() == 4);

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	draw_rect.left = pos.x;
	draw_rect.top = top_y < left_y ? top_y : left_y;
	draw_rect.right = pos.x + 32;
	draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int start_column = draw_rect.left - pos.x;
		int stop_column = draw_rect.right - pos.x;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
			int stop_y = left_y + (bottom_y - left_y) * column / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = (32 - column - 1) / 2;
				int mask_height = 32 - start_row * 2 - 1;

				unsigned char const* mask_ptr = mask.get_column(column);
				int                  mask_shift = 0;
				int                  y;
				int                  surplus;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					surplus = 0;
				}
				else
				{
					y = draw_rect.top;

					int rows = y - start_y;

					surplus = rows * mask_height;

					int skipped = surplus / height;

					surplus %= height;
					mask_ptr += skipped >> 1;
					if (skipped & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}

				unsigned char* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;
				int            row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int            row_count = row_stop - y;

				while (true)
				{
					*dest_ptr = alpha_blend_alpha(*dest_ptr, alpha, (*mask_ptr >> mask_shift) & 15);
					row_count--;
					if (row_count <= 0)
						break;
					dest_ptr = bitmap.advance_line(dest_ptr);
					surplus += mask_height;
					while (surplus >= height)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
						surplus -= height;
					}
				}
			}
		}
	}

	draw_rect.left = pos.x + 32;
	draw_rect.top = top_y < right_y ? top_y : right_y;
	draw_rect.right = pos.x + 64;
	draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
	if (intersect(draw_rect, clip_rect))
	{
		draw_rect = intersection(draw_rect, clip_rect);

		int start_column = draw_rect.left - pos.x - 32;
		int stop_column = draw_rect.right - pos.x - 32;

		for (int column = start_column; column < stop_column; column++)
		{
			int start_y = top_y + (right_y - top_y) * column / 32;
			int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
			int height = stop_y - start_y;

			if (start_y < draw_rect.bottom && stop_y > draw_rect.top && height > 0)
			{
				int start_row = column / 2;
				int mask_height = 32 - start_row * 2 - 1;

				unsigned char const* mask_ptr = mask.get_column(column + 32);
				int                  mask_shift = 0;
				int                  y;
				int                  surplus;

				if (start_y > draw_rect.top)
				{
					y = start_y;
					surplus = 0;
				}
				else
				{
					y = draw_rect.top;

					int rows = y - start_y;

					surplus = rows * mask_height;

					int skipped = surplus / height;

					surplus %= height;
					mask_ptr += skipped >> 1;
					if (skipped & 1)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
					}
				}

				unsigned char* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;
				int            row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
				int            row_count = row_stop - y;

				while (true)
				{
					*dest_ptr = alpha_blend_alpha(*dest_ptr, alpha, (*mask_ptr >> mask_shift) & 15);
					row_count--;
					if (row_count <= 0)
						break;
					dest_ptr = bitmap.advance_line(dest_ptr);
					surplus += mask_height;
					while (surplus >= height)
					{
						mask_shift = k_mask_bits - mask_shift;
						if (mask_shift == 0)
							mask_ptr++;
						surplus -= height;
					}
				}
			}
		}
	}
}

VA(0x00710b50, 0x26)
void shade_adventure_tile(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                          t_screen_rect const& clip_rect, t_quad<int> const& heights)
{
	shade_adventure_tile_helper(color, bitmap, pos, clip_rect, heights, true, true);
}

VA(0x00710b80, 0x2d)
void shade_adventure_tile_half(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                               t_screen_rect const& clip_rect, t_quad<int> const& heights, bool left)
{
	shade_adventure_tile_helper(color, bitmap, pos, clip_rect, heights, left, !left);
}

// Tints one quarter of a tile on the map, half the color and half of what is there. The tile
// has the shape drawn above the masked draw_adventure_tile onto a bitmap; `left` picks the
// half, and `top` the upper or the lower part of every column of that half, parted at the
// middle of the rows the column has, the odd row going to the lower part.
//
//                 /|\
//               /  |  \           T upper quarter of a half: start_y to the middle
//             / T  |  T \         B lower quarter of a half: the middle to stop_y
//             \ B  |  B /
//               \  |  /           The parting line runs from the left corner to the middle
//                 \|/             between top and bottom and on to the right corner.
VA(0x00710bb0, 0x3c5)
void shade_adventure_tile_quarter(unsigned short color, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point const& pos,
                                  t_screen_rect const& clip_rect, t_quad<int> const& heights, bool left, bool top)
{
	assert(is_normalized(clip_rect));
	unsigned short half_color = alpha_8(color);

	int left_y = pos.y - heights.left + 16;
	int top_y = pos.y - heights.top;
	int right_y = pos.y - heights.right + 16;
	int bottom_y = pos.y - heights.bottom + 32;

	t_screen_rect draw_rect;

	if (left)
	{
		draw_rect.left = pos.x;
		draw_rect.top = top_y < left_y ? top_y : left_y;
		draw_rect.right = pos.x + 32;
		draw_rect.bottom = bottom_y > left_y ? bottom_y : left_y;
		if (intersect(draw_rect, clip_rect))
		{
			draw_rect = intersection(draw_rect, clip_rect);

			int start_column = draw_rect.left - pos.x;
			int stop_column = draw_rect.right - pos.x;

			for (int column = start_column; column < stop_column; column++)
			{
				int start_y = top_y + (left_y - top_y) * (32 - column - 1) / 32;
				int stop_y = left_y + (bottom_y - left_y) * column / 32;
				int middle_y = start_y + (stop_y - start_y) / 2;

				if (top)
					stop_y = middle_y;
				else
					start_y = middle_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top)
				{
					int height = stop_y - start_y;

					if (height > 0)
					{
						int             y = start_y > draw_rect.top ? start_y : draw_rect.top;
						unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column;

						int row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
						int row_count = row_stop - y;

						while (row_count > 0)
						{
							*dest_ptr = alpha_8(*dest_ptr) + half_color;
							dest_ptr = bitmap.advance_line(dest_ptr);
							row_count--;
						}
					}
				}
			}
		}
	}
	else
	{
		draw_rect.left = pos.x + 32;
		draw_rect.top = top_y < right_y ? top_y : right_y;
		draw_rect.right = pos.x + 64;
		draw_rect.bottom = bottom_y > right_y ? bottom_y : right_y;
		if (intersect(draw_rect, clip_rect))
		{
			draw_rect = intersection(draw_rect, clip_rect);

			int start_column = draw_rect.left - pos.x - 32;
			int stop_column = draw_rect.right - pos.x - 32;

			for (int column = start_column; column < stop_column; column++)
			{
				int start_y = top_y + (right_y - top_y) * column / 32;
				int stop_y = right_y + (bottom_y - right_y) * (32 - column - 1) / 32;
				int middle_y = start_y + (stop_y - start_y) / 2;

				if (top)
					stop_y = middle_y;
				else
					start_y = middle_y;

				if (start_y < draw_rect.bottom && stop_y > draw_rect.top)
				{
					int height = stop_y - start_y;

					if (height > 0)
					{
						int             y = start_y > draw_rect.top ? start_y : draw_rect.top;
						unsigned short* dest_ptr = bitmap.advance_line(bitmap.get_data_ptr(), y) + pos.x + column + k_adventure_tile_width / 2;

						int row_stop = stop_y < draw_rect.bottom ? stop_y : draw_rect.bottom;
						int row_count = row_stop - y;

						while (row_count > 0)
						{
							*dest_ptr = alpha_8(*dest_ptr) + half_color;
							dest_ptr = bitmap.advance_line(dest_ptr);
							row_count--;
						}
					}
				}
			}
		}
	}
}
