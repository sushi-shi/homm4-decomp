#include "precompiled.h"

#include "bitmap_layer.h"

#include "abstract_bitmap.h"
#include "convert_16_bit.h"
#include "hue_pixel.h"
#include "progress_handler.h"
#include "streambuf_operators.h"

#include <string.h>

namespace
{
	// set_block_alpha() notes for so many pixels at a time what kind they are.
	i32 const k_block_shift = 5;
	i32 const k_block_size = 1 << k_block_shift;

	// What the pixels of a block are like. The files store it, in two bits for each block.
	enum t_block_opacity
	{
		k_block_clear,
		k_block_solid,
		k_block_keyed, // transparent and opaque ones
		k_block_mixed  // also something between
	};
}

t_bitmap_layer::~t_bitmap_layer()
{
}

bool t_bitmap_layer::contains(t_screen_point point) const
{
	if (!is_point_in_rect(point, m_rect))
		return false;
	if (m_alpha_depth == 0)
		return true;

	point -= m_rect.top_left();

	t_bitmap_row const& row = m_rows[point.y];

	if (point.x < row.left || point.x >= row.right)
		return false;

	i32 offset = row.offset - row.left + point.x;

	if (m_alpha_depth == 1)
		return data_contains(offset);

	i32 shift = (offset & 1) << 2;

	return ((m_alpha_mask[offset >> 1] >> shift) & 0xf) > 0;
}

i32 t_bitmap_layer::get_data_size() const
{
	if (m_rows.get() == NULL)
		return 0;

	t_bitmap_row const& row = m_rows[m_rect.height() - 1];

	return row.offset + row.right - row.left;
}

// Finds for each 32 pixels whether they are all transparent, all opaque, only these two or also
// something between. A byte holds four such blocks, 128 pixels; the size is a byte too large now
// and then, but the files store it so.
void t_bitmap_layer::set_block_alpha()
{
	u8 const* alpha = m_alpha_mask.get();

	if (alpha == NULL)
		return;

	i32 size = get_data_size();
	i32 shift = 0;

	i32 block_size = (size + 0x83) >> 7;

	m_block_alpha = new u8[block_size];

	u8* block = m_block_alpha.get();

	*block = 0;
	while (size > 0)
	{
		i32 count = k_block_size;

		if (size < count)
			count = size;
		size -= count;

		i32 opacity = *alpha & 0xf;

		count--;

		i32 alpha_shift = k_alpha_bits;
		i32 state;

		if (opacity == 0)
			state = k_block_clear;
		else if (opacity == k_opaque_alpha)
			state = k_block_solid;
		else
			state = k_block_mixed;
		while (count > 0 && state != k_block_mixed)
		{
			opacity = (*alpha >> alpha_shift) & 0xf;

			alpha_shift ^= k_alpha_bits;
			if (alpha_shift == 0)
				alpha++;
			if (opacity == 0)
			{
				if (state == k_block_solid)
					state = k_block_keyed;
			}
			else if (opacity == k_opaque_alpha)
			{
				if (state == k_block_clear)
					state = k_block_keyed;
			}
			else
				state = k_block_mixed;
			count--;
		}
		alpha += (count + 1) >> 1;
		*block |= state << shift;
		shift += 2;
		if (shift == 8)
		{
			block++;
			if (size > 0)
				*block = 0;
			shift = 0;
		}
	}
}

t_bitmap_layer_16::t_bitmap_layer_16(std::string const& name, t_screen_rect const& rect, i32 alpha_depth,
                                     t_bitmap_row const rows[], t_shared_array<u16>& data,
                                     t_shared_array<u8>& alpha_mask)
	: m_data(data)
{
	m_name = name;
	m_rect = rect;
	m_alpha_depth = alpha_depth;
	m_alpha_mask = alpha_mask;
	if (m_rect.height() <= 0)
	{
		m_rows = NULL;
		m_alpha_depth = 0;
		return;
	}
	m_rows = new t_bitmap_row[m_rect.height()];
	memcpy(m_rows.get(), rows, m_rect.height() * sizeof(t_bitmap_row));
	set_block_alpha();
}

t_bitmap_layer* t_bitmap_layer_16::adjust_brightness(i32 brightness) const
{
	t_bitmap_layer_16* result = new t_bitmap_layer_16(*this);

	if (brightness == k_normal_brightness)
		return result;

	i32 size = get_data_size();

	result->m_data = new u16[size];

	u16*       dest = result->m_data.get();
	u16 const* source = m_data.get();
	t_hue_pixel           pixel;

	while (size--)
	{
		pixel.set_color(*source);
		pixel.adjust_brightness(brightness);
		*dest++ = pixel.get_color();
		source++;
	}
	return result;
}

t_bitmap_layer* t_bitmap_layer_16::adjust_color(i32 hue, i32 hue_amount, i32 saturation, i32 brightness) const
{
	t_bitmap_layer_16* result = new t_bitmap_layer_16(*this);
	i32                size = get_data_size();

	result->m_data = new u16[size];

	u16*       dest = result->m_data.get();
	u16 const* source = m_data.get();
	t_hue_pixel           pixel;

	while (size--)
	{
		pixel.set_color(*source);
		pixel.adjust_hue(hue, hue_amount);
		pixel.adjust_brightness(brightness);
		pixel.adjust_saturation(saturation);
		*dest++ = pixel.get_color();
		source++;
	}
	return result;
}

t_bitmap_layer* t_bitmap_layer_16::adjust_saturation(i32 saturation) const
{
	t_bitmap_layer_16* result = new t_bitmap_layer_16(*this);

	if (saturation == k_normal_saturation)
		return result;

	i32 size = get_data_size();

	result->m_data = new u16[size];

	u16*       dest = result->m_data.get();
	u16 const* source = m_data.get();
	t_hue_pixel           pixel;

	while (size--)
	{
		pixel.set_color(*source);
		pixel.adjust_saturation(saturation);
		*dest++ = pixel.get_color();
		source++;
	}
	return result;
}

// The part of the layer that the lines cover. Transparent pixels at both ends of a line are left
// out, and so are the lines above the first pixel.
t_bitmap_layer* t_bitmap_layer_16::copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const
{
	t_screen_rect               rect;
	std::vector<t_bitmap_row>   rows;
	std::vector<u16> data;
	std::vector<u8>  alpha_mask;
	i32                         i = lines.size();
	i32                         first_row = origin.y - m_rect.top;
	i32                         line = 0;
	i32                         right = 0;

	if (first_row < 0)
	{
		line = -first_row;
		first_row = 0;
	}

	i32 height = m_rect.height() - first_row;

	if (height + line > i)
		height = i - line;

	rect.top = m_rect.top + first_row;
	rect.bottom = rect.top;
	rect.left = m_rect.right;
	rect.right = m_rect.left;

	i32 size = get_data_size();

	// The lines can lie wholly beside the picture. The original asked for a negative number of rows there, which its
	// library took for a small one after the multiplication wrapped.
	if (height > 0)
		rows.reserve(height);
	data.resize(size);
	alpha_mask.resize((size + 1) >> 1);

	t_bitmap_row const* row = m_rows.get() + first_row;
	i32                 alpha_depth = m_alpha_depth;
	t_bitmap_row        new_row;
	i32                 offset = 0;
	i32                 y = first_row;
	i32                 source_offset;

	while (y < first_row + height)
	{
		i32 left = lines[line].left - m_rect.left + origin.x;

		if (left < row->left)
			left = row->left;

		right = lines[line++].right - m_rect.left + origin.x;

		if (right > row->right)
			right = row->right;
		if (right < left)
			right = left;

		new_row.offset = offset;
		if (left < right)
		{
			source_offset = row->offset - row->left + left;

			i32                   count = right - left;
			u16 const* source = &m_data[source_offset];
			u16*       dest = &data[offset];
			i32                   dest_offset = offset >> 1;
			i32                   dest_shift = (offset & 1) << 2;
			u8*        alpha_dest = alpha_mask.begin() + dest_offset;

			if (m_alpha_mask.get() == NULL)
			{
				memcpy(dest, source, count << 1);
				offset += count;
				if (dest_shift != 0)
				{
					*alpha_dest++ |= 0xf0;
					dest_shift = 0;
					count--;
				}
				memset(alpha_dest, 0xff, count >> 1);
				if (count & 1)
				{
					alpha_dest += count >> 1;
					*alpha_dest = 0x0f;
				}
			}
			else
			{
				i32                  alpha_offset = source_offset >> 1;
				i32                  source_shift = (source_offset & 1) << 2;
				u8 const* alpha_source = m_alpha_mask.get() + alpha_offset;
				bool                 is_started = false;
				i32                  next = left + 1;

				for (i = 0; i < count; i++)
				{
					i32 alpha = (*alpha_source >> source_shift) & 0xf;

					source_shift = k_alpha_bits - source_shift;
					if (source_shift == 0)
						alpha_source++;
					if (alpha != 0)
						right = i + next;
					if (alpha == 0 && !is_started)
					{
						left++;
						source++;
					}
					else
					{
						is_started = true;
						if (dest_shift == 0)
						{
							*alpha_dest = alpha;
							dest_shift = k_alpha_bits;
						}
						else
						{
							*alpha_dest++ |= alpha << 4;
							dest_shift = 0;
						}
						*dest++ = *source++;
					}
				}
				if (right < left)
					right = left;
				offset += right - left;
			}
		}
		new_row.left = left;
		new_row.right = right;
		row++;
		y++;
		if (offset > 0)
		{
			rows.push_back(new_row);
			if (right > left)
				rect.bottom = rect.top + rows.size();
			if (left + m_rect.left < rect.left)
			{
				rect.left = left + m_rect.left;
				if (rows.size() > 1)
					alpha_depth = k_alpha_bits;
			}
			if (right + m_rect.left > rect.right)
			{
				rect.right = right + m_rect.left;
				if (rows.size() > 1)
					alpha_depth = k_alpha_bits;
			}
		}
		else
			rect.top++;
	}
	if (rect.right < rect.left)
		rect.right = rect.left;
	if (rect.bottom < rect.top)
		rect.bottom = rect.top;
	if (rect.left > m_rect.left)
	{
		i32 distance = rect.left - m_rect.left;

		i = rows.size();
		while (i--)
		{
			rows[i].left -= distance;
			rows[i].right -= distance;
		}
	}

	t_shared_array<u16> new_data;
	t_shared_array<u8>  new_alpha_data;

	if (offset > 0)
	{
		new_data = new u16[offset];
		memcpy(new_data.get(), data.begin(), offset << 1);
		if (alpha_depth > 0)
		{
			i32 alpha_size = (offset + 1) >> 1;

			new_alpha_data = new u8[alpha_size];
			memcpy(new_alpha_data.get(), alpha_mask.begin(), alpha_size);
		}
	}
	return new t_bitmap_layer_16(m_name, rect, alpha_depth, rows.begin(), new_data, new_alpha_data);
}

bool t_bitmap_layer_16::data_contains(i32 offset) const
{
	return true;
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u16 const* data)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                   offset = row->offset - row->left + left;
			u16 const* source = data + offset;
			i32                   count = right - left;
			u16*       dest_ptr = dest_row + left - rect.left;

			memcpy(dest_ptr, source, count * sizeof(u16));
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

// How the arrays of a layer lie to each other. All are asked with the number of a pixel among those
// that the layer stores; the rows follow each other, each from its `left` to its `right`:
//
//     data          p0 p1 p2 p3 ...     a color for each pixel
//
//                    7     4 3     0
//     alpha_mask    +-------+-------+
//      byte n / 2   |  odd  | even  |   how opaque the pixel is, 0 to 15
//                   +-------+-------+
//                    7  6 5  4 3  2 1  0
//     block_alpha   +----+----+----+----+
//      byte n / 128 | 96 | 64 | 32 | 0  |   the 32 pixels from there on: 0 all transparent,
//                   +----+----+----+----+   1 all opaque, 2 only these two, 3 shades too
static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u16 const* data, u8 const* alpha_mask,
                 u8 const* block_alpha)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                   offset = row->offset - row->left + left;
			u16 const* source = data + offset;
			i32                   remaining = right - left;
			u16*       dest_ptr = dest_row + left - rect.left;
			i32                   block = offset >> k_block_shift;
			i32                   shift = (block & 3) << 1;
			u8 const*  block_ptr = block_alpha + (block >> 2);
			i32                   count = k_block_size - (offset & (k_block_size - 1));

			while (remaining > 0)
			{
				if (count > remaining)
					count = remaining;
				remaining -= count;
				switch ((*block_ptr >> shift) & 3)
				{
				case k_block_clear:
					offset += count;
					source += count;
					dest_ptr += count;
					break;
				case k_block_solid:
					offset += count;
					while (count--)
						*dest_ptr++ = *source++;
					break;
				case k_block_keyed:
				case k_block_mixed:
				{
					u8 const* alpha_ptr = alpha_mask + (offset >> 1);

					if (offset & 1)
					{
						*dest_ptr = alpha_blend16(*dest_ptr, *source++, *alpha_ptr++ >> 4);
						dest_ptr++;
						offset++;
						count--;
					}

					offset += count;

					i32 odd = count & 1;

					count >>= 1;
					while (count--)
					{
						i32 alpha = *alpha_ptr++;

						*dest_ptr = alpha_blend16(*dest_ptr, *source++, alpha & 0xf);
						dest_ptr++;
						*dest_ptr = alpha_blend16(*dest_ptr, *source++, alpha >> 4);
						dest_ptr++;
					}
					if (odd)
					{
						*dest_ptr = alpha_blend16(*dest_ptr, *source++, *alpha_ptr & 0xf);
						dest_ptr++;
					}
					break;
				}
				}
				shift += 2;
				count = k_block_size;
				if (shift == 8)
				{
					shift = 0;
					block_ptr++;
				}
			}
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

void t_bitmap_layer_16::draw(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point) const
{
	switch (m_alpha_depth)
	{
	case 0:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get());
		break;
	case k_alpha_bits:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_alpha_mask.get(), m_block_alpha.get());
		break;
	}
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u16 const* data, i32 opacity)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                   offset = row->offset - row->left + left;
			u16 const* source = data + offset;
			i32                   count = right - left;
			u16*       dest_ptr = dest_row + left - rect.left;

			while (count--)
			{
				*dest_ptr = alpha_blend16(*dest_ptr, *source++, opacity);
				dest_ptr++;
			}
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u16 const* data, u8 const* alpha_mask, i32 opacity)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                   offset = row->offset - row->left + left;
			u16 const* source = data + offset;
			i32                   count = right - left;
			u16*       dest_ptr = dest_row + left - rect.left;
			u8 const*  alpha_ptr = alpha_mask + (offset >> 1);

			if (offset & 1)
			{
				*dest_ptr = alpha_blend16(*dest_ptr, *source++, multiply_alpha16(*alpha_ptr++ >> 4, opacity));
				dest_ptr++;
				count--;
			}

			i32 odd = count & 1;

			count >>= 1;
			while (count--)
			{
				i32 alpha = *alpha_ptr++;

				*dest_ptr = alpha_blend16(*dest_ptr, *source++, multiply_alpha16(alpha & 0xf, opacity));
				dest_ptr++;
				*dest_ptr = alpha_blend16(*dest_ptr, *source++, multiply_alpha16(alpha >> 4, opacity));
				dest_ptr++;
			}
			if (odd)
				*dest_ptr = alpha_blend16(*dest_ptr, *source, multiply_alpha16(*alpha_ptr & 0xf, opacity));
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

void t_bitmap_layer_16::draw(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point, i32 opacity) const
{
	switch (m_alpha_depth)
	{
	case 0:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), opacity);
		break;
	case k_alpha_bits:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_alpha_mask.get(), opacity);
		break;
	}
}

bool t_paletted_layer::data_contains(i32 offset) const
{
	return m_data[offset] != k_transparent_pixel;
}

t_paletted_16_layer::t_paletted_16_layer(t_bitmap_layer_24 const& layer)
	: t_paletted_layer(layer)
{
	std::vector<t_pixel_24> const&          palette = layer.get_palette();
	std::vector<t_pixel_24>::const_iterator color;

	m_palette.reserve(palette.size());
	for (color = palette.begin(); color != palette.end(); color++)
		m_palette.push_back(convert_to_16_bit(*color));
}

t_paletted_16_layer::t_paletted_16_layer(std::string const& name, t_screen_rect const& rect, i32 alpha_depth,
                                         std::vector<u16> const& palette, t_bitmap_row const rows[],
                                         t_shared_array<u8>& data, t_shared_array<u8>& alpha_mask)
{
	m_name = name;
	m_rect = rect;
	m_alpha_depth = alpha_depth;
	m_palette = palette;
	m_data = data;
	m_alpha_mask = alpha_mask;
	if (m_rect.height() <= 0)
	{
		m_rows = NULL;
		m_alpha_depth = 0;
		return;
	}
	m_rows = new t_bitmap_row[m_rect.height()];
	memcpy(m_rows.get(), rows, m_rect.height() * sizeof(t_bitmap_row));
	set_block_alpha();
}

t_bitmap_layer* t_paletted_16_layer::adjust_brightness(i32 brightness) const
{
	t_paletted_16_layer* result = new t_paletted_16_layer(*this);

	if (brightness == k_normal_brightness)
		return result;

	u16* color = result->m_palette.begin();
	i32             count = result->m_palette.size();
	t_hue_pixel     pixel;

	while (count--)
	{
		pixel.set_color(*color);
		pixel.adjust_brightness(brightness);
		*color++ = pixel.get_color();
	}
	return result;
}

t_bitmap_layer* t_paletted_16_layer::adjust_color(i32 hue, i32 hue_amount, i32 saturation, i32 brightness) const
{
	t_paletted_16_layer* result = new t_paletted_16_layer(*this);
	u16*      color = result->m_palette.begin();
	i32                  count = result->m_palette.size();
	t_hue_pixel          pixel;

	while (count--)
	{
		pixel.set_color(*color);
		pixel.adjust_brightness(brightness);
		pixel.adjust_hue(hue, hue_amount);
		pixel.adjust_saturation(saturation);
		*color++ = pixel.get_color();
	}
	return result;
}

t_bitmap_layer* t_paletted_16_layer::adjust_saturation(i32 saturation) const
{
	t_paletted_16_layer* result = new t_paletted_16_layer(*this);

	if (saturation == k_normal_saturation)
		return result;

	u16* color = result->m_palette.begin();
	i32             count = result->m_palette.size();
	t_hue_pixel     pixel;

	while (count--)
	{
		pixel.set_color(*color);
		pixel.adjust_saturation(saturation);
		*color++ = pixel.get_color();
	}
	return result;
}

// Retail bug: an opaque layer that is cut to an uneven shape becomes one with a transparent color,
// so its pixels of color 0 are holes. No combat object of the game has an opaque layer that is not
// empty.
t_bitmap_layer* t_paletted_16_layer::copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const
{
	t_screen_rect               rect;
	std::vector<t_bitmap_row>   rows;
	std::vector<u8>  data;
	std::vector<u8>  alpha_mask;
	i32                         i = lines.size();
	i32                         first_row = origin.y - m_rect.top;
	i32                         line = 0;
	i32                         right = 0;

	if (first_row < 0)
	{
		line = -first_row;
		first_row = 0;
	}

	i32 height = m_rect.height() - first_row;

	if (height + line > i)
		height = i - line;

	rect.top = m_rect.top + first_row;
	rect.bottom = rect.top;
	rect.left = m_rect.right;
	rect.right = m_rect.left;

	i32 size = get_data_size();

	// The lines can lie wholly beside the picture. The original asked for a negative number of rows there, which its
	// library took for a small one after the multiplication wrapped.
	if (height > 0)
		rows.reserve(height);
	data.resize(size);
	alpha_mask.resize((size + 1) >> 1);

	t_bitmap_row const* row = m_rows.get() + first_row;
	i32                 alpha_depth = m_alpha_depth;
	t_bitmap_row        new_row;
	i32                 offset = 0;
	i32                 y = first_row;
	i32                 source_offset;

	while (y < first_row + height)
	{
		i32 left = lines[line].left - m_rect.left + origin.x;

		if (left < row->left)
			left = row->left;

		right = lines[line++].right - m_rect.left + origin.x;

		if (right > row->right)
			right = row->right;
		if (right < left)
			right = left;

		new_row.offset = offset;
		if (left < right)
		{
			source_offset = row->offset - row->left + left;

			i32                  count = right - left;
			u8 const* source = &m_data[source_offset];
			u8*       dest = &data[offset];
			i32                  dest_offset = offset >> 1;
			i32                  dest_shift = (offset & 1) << 2;
			u8*       alpha_dest = alpha_mask.begin() + dest_offset;

			if (m_alpha_mask.get() == NULL)
			{
				if (alpha_depth > 0)
				{
					while (left < right && *source == k_transparent_pixel)
					{
						left++;
						source++;
					}
					while (left < right && source[right - left - 1] == k_transparent_pixel)
						right--;
					count = right - left;
				}
				memcpy(dest, source, count);
				offset += count;
			}
			else
			{
				i32                  alpha_offset = source_offset >> 1;
				i32                  source_shift = (source_offset & 1) << 2;
				u8 const* alpha_source = m_alpha_mask.get() + alpha_offset;
				bool                 is_started = false;
				i32                  next = left + 1;

				for (i = 0; i < count; i++)
				{
					i32 alpha = (*alpha_source >> source_shift) & 0xf;

					source_shift = k_alpha_bits - source_shift;
					if (source_shift == 0)
						alpha_source++;
					if (alpha != 0)
						right = i + next;
					if (alpha == 0 && !is_started)
					{
						left++;
						source++;
					}
					else
					{
						is_started = true;
						if (dest_shift == 0)
						{
							*alpha_dest = alpha;
							dest_shift = k_alpha_bits;
						}
						else
						{
							*alpha_dest++ |= alpha << 4;
							dest_shift = 0;
						}
						*dest++ = *source++;
					}
				}
				if (right < left)
					right = left;
				offset += right - left;
			}
		}
		new_row.left = left;
		new_row.right = right;
		row++;
		y++;
		if (offset > 0)
		{
			rows.push_back(new_row);
			if (right > left)
				rect.bottom = rect.top + rows.size();
			if (left + m_rect.left < rect.left)
			{
				rect.left = left + m_rect.left;
				if (alpha_depth == 0 && rows.size() > 1)
					alpha_depth = 1;
			}
			if (right + m_rect.left > rect.right)
			{
				rect.right = right + m_rect.left;
				if (alpha_depth == 0 && rows.size() > 1)
					alpha_depth = 1;
			}
		}
		else
			rect.top++;
	}
	if (rect.right < rect.left)
		rect.right = rect.left;
	if (rect.bottom < rect.top)
		rect.bottom = rect.top;
	if (rect.left > m_rect.left)
	{
		i32 distance = rect.left - m_rect.left;

		i = rows.size();
		while (i--)
		{
			rows[i].left -= distance;
			rows[i].right -= distance;
		}
	}

	t_shared_array<u8> new_data;
	t_shared_array<u8> new_alpha_data;

	if (offset > 0)
	{
		new_data = new u8[offset];
		memcpy(new_data.get(), data.begin(), offset);
		if (alpha_depth > 0)
		{
			i32 alpha_size = (offset + 1) >> 1;

			new_alpha_data = new u8[alpha_size];
			memcpy(new_alpha_data.get(), alpha_mask.begin(), alpha_size);
		}
	}
	return new t_paletted_16_layer(m_name, rect, alpha_depth, m_palette, rows.begin(), new_data, new_alpha_data);
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, u16 const* palette)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  count = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;

			while (count--)
				*dest_ptr++ = palette[*source++];
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

static void draw_transparent(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                             t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, u16 const* palette)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  count = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;

			while (count--)
			{
				if (*source != k_transparent_pixel)
					*dest_ptr = palette[*source];
				source++;
				dest_ptr++;
			}
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, u16 const* palette,
                 u8 const* alpha_mask, u8 const* block_alpha)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  remaining = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;
			i32                  block = offset >> k_block_shift;
			i32                  shift = (block & 3) << 1;
			u8 const* block_ptr = block_alpha + (block >> 2);
			i32                  count = k_block_size - (offset & (k_block_size - 1));

			while (remaining > 0)
			{
				if (count > remaining)
					count = remaining;
				remaining -= count;
				switch ((*block_ptr >> shift) & 3)
				{
				case k_block_clear:
					offset += count;
					source += count;
					dest_ptr += count;
					break;
				case k_block_solid:
					offset += count;
					while (count--)
						*dest_ptr++ = palette[*source++];
					break;
				case k_block_keyed:
					offset += count;
					while (count--)
					{
						if (*source != k_transparent_pixel)
							*dest_ptr = palette[*source];
						source++;
						dest_ptr++;
					}
					break;
				case k_block_mixed:
				{
					i32 const            k_max_pairs = 4; // that a pass blends: eight pixels, with four bytes of alpha
					u8 const* alpha_ptr = alpha_mask + (offset >> 1);

					if (offset & 1)
					{
						*dest_ptr = alpha_blend16(*dest_ptr, palette[*source++], *alpha_ptr++ >> 4);
						dest_ptr++;
						offset++;
						count--;
					}

					offset += count;

					static u32        background;
					static u32        source_high;
					static u32        source_low;
					static u32        alpha;
					static u32        pixels;
					static u32*       dest_pair;
					static u32 const* source_long;
					static u32 const* alpha_long;

					i32 odd = count & 1;

					count >>= 1;
					alpha_long = reinterpret_cast<u32 const*>(alpha_ptr);
					source_long = reinterpret_cast<u32 const*>(source);
					dest_pair = reinterpret_cast<u32*>(dest_ptr);
					pixels = 0;

					i32 pairs = count;

					while (count)
					{
						if (count < k_max_pairs)
						{
							alpha = 0;
							memcpy(&alpha, alpha_long, count);
							if (count <= 2)
							{
								source_low = 0;
								memcpy(&source_low, source_long, count << 1);
							}
							else
							{
								source_low = *source_long++;
								source_high = *reinterpret_cast<u16 const*>(source_long);
							}
						}
						else
						{
							alpha = *alpha_long++;
							source_low = *source_long++;
							source_high = *source_long++;
						}

						background = *dest_pair;
						pixels = alpha_blend16(background & 0xffff, palette[source_low & 0xff], alpha & 0xf);
						pixels |= alpha_blend16(background >> 16, palette[(source_low >> 8) & 0xff], (alpha >> 4) & 0xf) << 16;
						*dest_pair = pixels;
						count--;
						if (count <= 0)
							break;
						dest_pair++;

						background = *dest_pair;
						pixels = alpha_blend16(background & 0xffff, palette[(source_low >> 16) & 0xff], (alpha >> 8) & 0xf);
						pixels |= alpha_blend16(background >> 16, palette[(source_low >> 24) & 0xff], (alpha >> 12) & 0xf) << 16;
						*dest_pair = pixels;
						count--;
						if (count <= 0)
							break;
						dest_pair++;

						background = *dest_pair;
						pixels = alpha_blend16(background & 0xffff, palette[source_high & 0xff], (alpha >> 16) & 0xf);
						pixels |= alpha_blend16(background >> 16, palette[(source_high >> 8) & 0xff], (alpha >> 20) & 0xf) << 16;
						*dest_pair = pixels;
						count--;
						if (count <= 0)
							break;
						dest_pair++;

						background = *dest_pair;
						pixels = alpha_blend16(background & 0xffff, palette[(source_high >> 16) & 0xff], (alpha >> 24) & 0xf);

						i32 blend = alpha_blend16(background >> 16, palette[source_high >> 24], alpha >> 28);

						pixels |= blend << 16;
						*dest_pair = pixels;
						count--;
						if (count <= 0)
							break;
						dest_pair++;
					}
					dest_ptr += pairs << 1;
					source += pairs << 1;
					alpha_ptr += pairs;
					if (odd)
					{
						*dest_ptr = alpha_blend16(*dest_ptr, palette[*source++], *alpha_ptr & 0xf);
						dest_ptr++;
					}
					break;
				}
				}
				shift += 2;
				count = k_block_size;
				if (shift == 8)
				{
					shift = 0;
					block_ptr++;
				}
			}
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

void t_paletted_16_layer::draw(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point) const
{
	switch (m_alpha_depth)
	{
	case 0:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_palette.begin());
		break;
	case 1:
		::draw_transparent(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_palette.begin());
		break;
	case k_alpha_bits:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_palette.begin(), m_alpha_mask.get(), m_block_alpha.get());
		break;
	}
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, u16 const* palette, i32 opacity)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  count = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;

			while (count--)
			{
				*dest_ptr = alpha_blend16(*dest_ptr, palette[*source++], opacity);
				dest_ptr++;
			}
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

static void draw_transparent(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                             t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, u16 const* palette, i32 opacity)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  count = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;

			while (count--)
			{
				if (*source != k_transparent_pixel)
					*dest_ptr = alpha_blend16(*dest_ptr, palette[*source], opacity);
				source++;
				dest_ptr++;
			}
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

static void draw(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                 t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, u16 const* palette,
                 u8 const* alpha_mask, i32 opacity)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  count = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;
			u8 const* alpha_ptr = alpha_mask + (offset >> 1);

			if (offset & 1)
			{
				*dest_ptr = alpha_blend16(*dest_ptr, palette[*source++], multiply_alpha16(*alpha_ptr++ >> 4, opacity));
				dest_ptr++;
				count--;
			}

			i32 odd = count & 1;

			count >>= 1;
			while (count--)
			{
				i32 alpha = *alpha_ptr++;

				*dest_ptr = alpha_blend16(*dest_ptr, palette[*source++], multiply_alpha16(alpha & 0xf, opacity));
				dest_ptr++;
				*dest_ptr = alpha_blend16(*dest_ptr, palette[*source++], multiply_alpha16(alpha >> 4, opacity));
				dest_ptr++;
			}
			if (odd)
				*dest_ptr = alpha_blend16(*dest_ptr, palette[*source], multiply_alpha16(*alpha_ptr & 0xf, opacity));
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

void t_paletted_16_layer::draw(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point, i32 opacity) const
{
	switch (m_alpha_depth)
	{
	case 0:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_palette.begin(), opacity);
		break;
	case 1:
		::draw_transparent(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_palette.begin(), opacity);
		break;
	case k_alpha_bits:
		::draw(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), m_palette.begin(), m_alpha_mask.get(), opacity);
		break;
	}
}

// Never called.
void t_bitmap_layer_24::init(std::string const& name, t_screen_rect const& rect, i32 alpha_depth,
                             std::vector<t_pixel_24> const& palette, t_bitmap_row const rows[], u8 const data[],
                             u8 const alpha_mask[])
{
	m_name = name;
	m_rect = rect;
	m_alpha_depth = alpha_depth;
	m_palette = palette;
	if (m_rect.height() <= 0)
	{
		m_rows = NULL;
		m_data = NULL;
		m_alpha_mask = NULL;
		m_alpha_depth = 0;
		return;
	}
	m_rows = new t_bitmap_row[m_rect.height()];
	memcpy(m_rows.get(), rows, m_rect.height() * sizeof(t_bitmap_row));

	t_bitmap_row const& row = m_rows[m_rect.height() - 1];
	i32                 size = row.get_width() + row.offset;

	m_data = new u8[size];
	memcpy(m_data.get(), data, size);
	if (alpha_depth < k_alpha_bits)
		m_alpha_mask = NULL;
	else
	{
		size = (size + 1) >> 1;
		m_alpha_mask = new u8[size];
		memcpy(m_alpha_mask.get(), alpha_mask, size);
		set_block_alpha();
	}
}

// Never called.
void t_bitmap_layer_24::init(std::string const& name, t_screen_rect const& rect, i32 alpha_depth,
                             std::vector<t_pixel_24> const& palette, t_bitmap_row const rows[],
                             t_shared_array<u8>& data, t_shared_array<u8>& alpha_mask)
{
	m_name = name;
	m_rect = rect;
	m_alpha_depth = alpha_depth;
	m_palette = palette;
	m_data = data;
	m_alpha_mask = alpha_mask;
	if (m_rect.height() <= 0)
	{
		m_rows = NULL;
		m_alpha_depth = 0;
		return;
	}
	m_rows = new t_bitmap_row[m_rect.height()];
	memcpy(m_rows.get(), rows, m_rect.height() * sizeof(t_bitmap_row));
}

t_bitmap_layer* t_bitmap_layer_24::adjust_brightness(i32 brightness) const
{
	t_bitmap_layer_24* result = new t_bitmap_layer_24(*this);

	if (brightness == k_normal_brightness)
		return result;

	t_pixel_24* color = result->m_palette.begin();
	i32         count = result->m_palette.size();
	t_hue_pixel pixel;

	while (count--)
	{
		pixel.set_color(color->red, color->green, color->blue);
		pixel.adjust_brightness(brightness);
		*color++ = pixel.get_pixel_24();
	}
	return result;
}

t_bitmap_layer* t_bitmap_layer_24::adjust_color(i32 hue, i32 hue_amount, i32 saturation, i32 brightness) const
{
	t_bitmap_layer_24* result = new t_bitmap_layer_24(*this);
	t_pixel_24*        color = result->m_palette.begin();
	i32                count = result->m_palette.size();
	t_hue_pixel        pixel;

	while (count--)
	{
		pixel.set_color(color->red, color->green, color->blue);
		pixel.adjust_hue(hue, hue_amount);
		pixel.adjust_brightness(brightness);
		pixel.adjust_saturation(saturation);
		*color++ = pixel.get_pixel_24();
	}
	return result;
}

t_bitmap_layer* t_bitmap_layer_24::adjust_saturation(i32 saturation) const
{
	t_bitmap_layer_24* result = new t_bitmap_layer_24(*this);

	if (saturation == k_normal_saturation)
		return result;

	t_pixel_24* color = result->m_palette.begin();
	i32         count = result->m_palette.size();
	t_hue_pixel pixel;

	while (count--)
	{
		pixel.set_color(color->red, color->green, color->blue);
		pixel.adjust_saturation(saturation);
		*color++ = pixel.get_pixel_24();
	}
	return result;
}

// Reads in parts of 64 KB, so that the progress shows. A stream that ends early ends the reading.
i32 read(std::streambuf& stream, void* data, u32 size, t_progress_handler* handler)
{
	if (handler == NULL)
		return read(stream, data, size);

	char* dest = static_cast<char*>(data);
	i32   result = 0;

	while (size > 0)
	{
		i32 part = size;

		if (part > 0x10000)
			part = 0x10000;

		i32 count = read(stream, dest, part);

		if (count < part)
			size = 0;
		else
			size -= count;
		handler->increment(count);
		dest += count;
		result += count;
	}
	return result;
}

// A layer in a file, with the bytes of each part:
//
//     2        2         3 a color  string  1       16     8 a row
//     +--------+---------+---------+------+-------+------+------+
//     | colors | version | palette | name | depth | rect | rows |  ...
//     +--------+---------+---------+------+-------+------+------+
//
//          1 a pixel   half a byte   2 bits for 32 pixels
//          +--------+--------------+----------------------+
//     ...  |  data  |  alpha_mask  |     block_alpha      |
//          +--------+--------------+----------------------+
//
// The two masks are there only for a depth of 4, and the second one from version 1 on. A layer
// without height ends behind `rect`.
bool t_bitmap_layer_24::read(std::streambuf& stream, t_progress_handler* handler)
{
	i32 palette_size = get<u16>(stream);
	i32 version = get<u16>(stream);

	m_palette.resize(palette_size);
	::read(stream, m_palette.begin(), m_palette.size() * sizeof(t_pixel_24), handler);
	if (!read_string16(stream, m_name))
		return false;
	m_alpha_depth = stream.sbumpc();
	::read(stream, &m_rect, sizeof(m_rect));
	if (handler != NULL)
		handler->increment(m_name.length() + 0x17); // the bytes read so far besides the colors
	if (m_rect.height() <= 0)
	{
		m_rows = NULL;
		m_data = NULL;
		return true;
	}
	m_rows = new t_bitmap_row[m_rect.height()];
	::read(stream, m_rows.get(), m_rect.height() * sizeof(t_bitmap_row), handler);

	t_bitmap_row const& row = m_rows[m_rect.height() - 1];
	i32                 size = row.get_width() + row.offset;

	m_data = new u8[size];
	::read(stream, m_data.get(), size, handler);
	if (m_alpha_depth < k_alpha_bits)
		m_alpha_mask = NULL;
	else
	{
		i32 alpha_size = (size + 1) >> 1;

		m_alpha_mask = new u8[alpha_size];
		::read(stream, m_alpha_mask.get(), alpha_size, handler);
		if (version == 0)
			set_block_alpha();
		else
		{
			i32 block_size = (size + 0x83) >> 7;

			m_block_alpha = new u8[block_size];
			::read(stream, m_block_alpha.get(), block_size, handler);
		}
	}
	return true;
}

// Never called. The size of the blocks is that of version 1.
bool t_bitmap_layer_24::write(std::streambuf& stream) const
{
	put<u16>(stream, m_palette.size());
	put<u16>(stream, 1);
	::write(stream, m_palette.begin(), m_palette.size() * sizeof(t_pixel_24));
	if (!write_string16(stream, m_name))
		return false;
	stream.sputc(m_alpha_depth);
	::write(stream, &m_rect, sizeof(m_rect));
	if (m_rect.height() <= 0)
		return true;
	::write(stream, m_rows.get(), m_rect.height() * sizeof(t_bitmap_row));

	t_bitmap_row const& row = m_rows[m_rect.height() - 1];
	i32                 size = row.get_width() + row.offset;

	::write(stream, m_data.get(), size);
	if (m_alpha_depth >= k_alpha_bits)
	{
		i32 alpha_size = (size + 1) >> 1;
		i32 block_size = (size + 0x83) >> 7;

		::write(stream, m_alpha_mask.get(), alpha_size);
		::write(stream, m_block_alpha.get(), block_size);
	}
	return true;
}

namespace
{
	// Colors of 24 bits from the table of a layer.
	class t_paletted_24_source
	{
	public:
		t_paletted_24_source(t_pixel_24 const* palette)
		{
			m_palette = palette;
		}

		u16 blend_pixel(u16 background, u8 pixel, i32 alpha)
		{
			return alpha_blend16(background, convert_to_16_bit(m_palette[pixel]), alpha);
		}
		u16 get_pixel(u16 background, u8 pixel)
		{
			return convert_to_16_bit(m_palette[pixel]);
		}

	protected:
		t_pixel_24 const* m_palette;
	};

	// The same, but the layer as a whole lets the background through.
	class t_blended_paletted_24_source : public t_paletted_24_source
	{
	public:
		t_blended_paletted_24_source(t_pixel_24 const* palette, i32 opacity)
			: t_paletted_24_source(palette)
		{
			m_opacity = opacity;
		}

		u16 blend_pixel(u16 background, u8 pixel, i32 alpha)
		{
			return alpha_blend16(background, convert_to_16_bit(m_palette[pixel]), multiply_alpha16(alpha, m_opacity));
		}
		u16 get_pixel(u16 background, u8 pixel)
		{
			return alpha_blend16(background, convert_to_16_bit(m_palette[pixel]), m_opacity);
		}

	private:
		i32 m_opacity;
	};

	// Each draws the pixels of a part of a line; the offset is the one of the
	// first pixel in the layer.
	template <class t_source>
	class t_simple_draw
	{
	public:
		t_simple_draw(t_source source)
			: m_source(source)
		{
		}

		void draw(i32 count, u16* dest, u8 const* pixel, i32 offset)
		{
			while (count--)
			{
				*dest = m_source.get_pixel(*dest, *pixel++);
				dest++;
			}
		}

	private:
		t_source m_source;
	};

	template <class t_source>
	class t_draw_alpha_1
	{
	public:
		t_draw_alpha_1(t_source source)
			: m_source(source)
		{
		}

		void draw(i32 count, u16* dest, u8 const* pixel, i32 offset)
		{
			while (count--)
			{
				if (*pixel != k_transparent_pixel)
					*dest = m_source.get_pixel(*dest, *pixel);
				dest++;
				pixel++;
			}
		}

	private:
		t_source m_source;
	};

	template <class t_source>
	class t_draw_alpha_4
	{
	public:
		t_draw_alpha_4(t_source source, u8 const* alpha_mask)
			: m_source(source)
		{
			m_alpha_mask = alpha_mask;
		}

		void draw(i32 count, u16* dest, u8 const* pixel, i32 offset)
		{
			u8 const* alpha_ptr = m_alpha_mask + (offset >> 1);

			if (offset & 1)
			{
				*dest = m_source.blend_pixel(*dest, *pixel++, *alpha_ptr++ >> 4);
				dest++;
				count--;
			}

			i32 odd = count & 1;

			count >>= 1;
			while (count--)
			{
				i32 alpha = *alpha_ptr++;

				*dest = m_source.blend_pixel(*dest, *pixel++, alpha & 0xf);
				dest++;
				*dest = m_source.blend_pixel(*dest, *pixel++, alpha >> 4);
				dest++;
			}
			if (odd)
				*dest = m_source.blend_pixel(*dest, *pixel, *alpha_ptr & 0xf);
		}

	private:
		t_source             m_source;
		u8 const* m_alpha_mask;
	};
}

template <class t_pixel_draw>
void draw_layer(t_screen_rect rect, t_abstract_bitmap<u16>& dest, t_screen_point dest_point,
                t_screen_rect const& layer_rect, t_bitmap_row const* rows, u8 const* data, t_pixel_draw pixel_draw)
{
	t_screen_point dest_offset = dest_point - rect.top_left();
	t_screen_rect  dest_rect;

	dest_rect = intersection(intersection(rect, layer_rect) + dest_offset, dest.get_rect());
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;

	rect = dest_rect - dest_offset - layer_rect.top_left();

	i32                 height = dest_rect.height();
	i32                 pitch = dest.get_pitch(); // Never read
	u16*     dest_row = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;
	t_bitmap_row const* row = rows + rect.top;

	while (height--)
	{
		i32 left;
		i32 right;

		if (rect.left < row->left)
			left = row->left;
		else
			left = rect.left;
		if (rect.right > row->right)
			right = row->right;
		else
			right = rect.right;
		if (left < right)
		{
			i32                  offset = row->offset - row->left + left;
			u8 const* source = data + offset;
			i32                  count = right - left;
			u16*      dest_ptr = dest_row + left - rect.left;

			pixel_draw.draw(count, dest_ptr, source, offset);
		}
		row++;
		dest_row = dest.advance_line(dest_row);
	}
}

void t_bitmap_layer_24::draw(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point) const
{
	t_paletted_24_source source(m_palette.begin());

	switch (m_alpha_depth)
	{
	case 0:
	{
		t_simple_draw<t_paletted_24_source> pixel_draw(source);

		draw_layer(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), pixel_draw);
		break;
	}
	case 1:
	{
		t_draw_alpha_1<t_paletted_24_source> pixel_draw(source);

		draw_layer(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), pixel_draw);
		break;
	}
	case k_alpha_bits:
	{
		t_draw_alpha_4<t_paletted_24_source> pixel_draw(source, m_alpha_mask.get());

		draw_layer(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), pixel_draw);
		break;
	}
	}
}

void t_bitmap_layer_24::draw(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point, i32 opacity) const
{
	t_blended_paletted_24_source source(m_palette.begin(), opacity);

	switch (m_alpha_depth)
	{
	case 0:
	{
		t_simple_draw<t_blended_paletted_24_source> pixel_draw(source);

		draw_layer(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), pixel_draw);
		break;
	}
	case 1:
	{
		t_draw_alpha_1<t_blended_paletted_24_source> pixel_draw(source);

		draw_layer(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), pixel_draw);
		break;
	}
	case k_alpha_bits:
	{
		t_draw_alpha_4<t_blended_paletted_24_source> pixel_draw(source, m_alpha_mask.get());

		draw_layer(rect, bitmap, point, m_rect, m_rows.get(), m_data.get(), pixel_draw);
		break;
	}
	}
}

// Nothing cuts a layer before it has the colors of the screen.
t_bitmap_layer* t_bitmap_layer_24::copy(t_screen_point const& origin, std::vector<t_bitmap_line> const& lines) const
{
	return NULL;
}
