#include "precompiled.h"

#include "scale_bitmap.h"

#include <assert.h>
#include <string.h>
#include <vector>

#include "bitmap_group.h"
#include "bitmap_layer.h"
#include "convert_16_bit.h"
#include "screen_rect.h"
#include "shared_array.h"

namespace
{
	// The sum of what falls on one pixel of the result. A whole pixel weighs k_full_weight.
	struct t_int_pixel
	{
		u32 blue;
		u32 green;
		u32 red;
		u32 alpha;           // opacities from 0 to k_opaque_alpha, by the weight of their pixels
		u32 weight; // the same divided by 15: what the colors are multiplied with
	};

	// Lengths and places are calculated in parts of a pixel.
	i32 const          k_scale_shift = 10;
	i32 const          k_scale_unit = 1 << k_scale_shift;
	i32 const          k_full_weight_shift = 2 * k_scale_shift;
	u32 const k_full_weight = 1 << k_full_weight_shift;
}

// Adds a line to the pixels of the result, whose first one stands where the first pixel of the line
// falls. The amount is the height that the line has there.
static void draw_scan_line(t_bitmap_layer_24 const& layer, i32 row_num, t_int_pixel* dest, i32 scale, i32 amount)
{
	t_bitmap_row const* row = layer.get_row(row_num);
	t_screen_rect       rect = layer.get_rect();
	i32                 x = row->left + rect.left;
	i32                 right = row->right + rect.left;

	if (x >= right)
		return;

	u8 const* data = layer.get_data() + row->offset;
	u8 const* alpha_ptr = NULL;
	i32                  alpha_shift;
	i32                  pixel_weight = scale * amount;
	i32                  max_weight = amount << k_scale_shift;
	i32                  alpha_depth = layer.get_alpha_depth();
	i32                  alpha = k_opaque_alpha;
	t_pixel_24 const*    palette = layer.get_palette().begin();
	i32                  dest_weight = (x * scale) & (k_scale_unit - 1);
	i32                  remaining = pixel_weight;
	t_pixel_24           color;

	dest_weight *= amount;
	if (alpha_depth == k_alpha_bits)
	{
		alpha_ptr = layer.get_alpha_mask() + (row->offset >> 1);
		alpha_shift = (row->offset & 1) << 2;
	}
	switch (alpha_depth)
	{
	case 1:
		alpha = *data != k_transparent_pixel ? k_opaque_alpha : 0;
		break;
	case k_alpha_bits:
		if (alpha_shift == 0)
		{
			alpha = *alpha_ptr & 15;
			alpha_shift = k_alpha_bits;
		}
		else
		{
			alpha = *alpha_ptr >> 4;
			alpha_shift = 0;
			alpha_ptr++;
		}
		break;
	}
	color = palette[*data++];
	for (;;)
	{
		i32 weight;

		if (remaining + dest_weight <= max_weight)
			weight = remaining;
		else
			weight = max_weight - dest_weight;

		i32 alpha_weight = weight * alpha;

		assert(alpha_weight >= 0);

		i32 color_weight = alpha_weight / k_opaque_alpha;

		dest->red += color.red * color_weight;
		dest->blue += color.blue * color_weight;
		dest->green += color.green * color_weight;
		dest->weight += color_weight;
		dest->alpha += alpha_weight;
		dest_weight += weight;
		if (dest_weight == max_weight)
		{
			dest++;
			dest_weight = 0;
		}
		remaining -= weight;
		if (remaining == 0)
		{
			x++;
			if (x >= right)
				break;
			switch (alpha_depth)
			{
			case 1:
				alpha = *data != k_transparent_pixel ? k_opaque_alpha : 0;
				break;
			case k_alpha_bits:
				if (alpha_shift == 0)
				{
					alpha = *alpha_ptr & 15;
					alpha_shift = k_alpha_bits;
				}
				else
				{
					alpha = *alpha_ptr >> 4;
					alpha_shift = 0;
					alpha_ptr++;
				}
				break;
			}
			color = palette[*data++];
			remaining = pixel_weight;
		}
	}
}

// The lines of the result: from the first to the last pixel on which something falls.
//
// A line of the picture is `scale` parts of a pixel high, and 1024 parts make a line of the
// result. A line that lies across the border of two counts for both, each time with the
// part that falls there. With a scale of 0.4, which is 409 parts, line 2 gives 206 parts to
// one and 203 to the next:
//
//      lines of the picture    |---0---|---1---|---2----|---3---|---4---|---5---|
//      lines of the result     |---------0---------|---------1----------|---2---
//                              0                  1024                 2048
//
// The first line of the result can begin within a pixel: start_coverage is what stands in front.
static void compute_rows(t_bitmap_layer_24 const& layer, std::vector<t_bitmap_row>& rows, t_screen_rect& dest_rect,
                         i32 scale)
{
	t_screen_rect rect = layer.get_rect();
	i32           height = layer.get_height();
	i32           max_width = (rect.right * scale + k_scale_unit - 1) >> k_scale_shift;
	i32           start_coverage = (rect.top * scale) & (k_scale_unit - 1);

	dest_rect.left = (rect.left * scale) >> k_scale_shift;
	dest_rect.top = (rect.top * scale) >> k_scale_shift;
	dest_rect.right = dest_rect.left;
	rows.clear();
	rows.reserve(height);

	i32          y = 0;
	i32          coverage = start_coverage;
	i32          remaining = scale;
	t_bitmap_row row;

	row.left = max_width;
	row.right = 0;
	row.offset = 0;
	while (y < height)
	{
		i32 amount;

		if (remaining + coverage > k_scale_unit)
			amount = k_scale_unit - coverage;
		else
			amount = remaining;

		t_bitmap_row const* source = layer.get_row(y);
		i32                 x = source->left + rect.left;
		i32                 left = ((x * scale) >> k_scale_shift) - dest_rect.left;

		if (x < source->right + rect.left)
		{
			if (left < row.left)
				row.left = left;

			i32 right = (((source->right + rect.left) * scale + k_scale_unit - 1) >> k_scale_shift) - dest_rect.left;

			if (right > row.right)
				row.right = right;
		}
		coverage += amount;
		remaining -= amount;
		if (remaining == 0)
		{
			y++;
			remaining = scale;
		}
		if (coverage == k_scale_unit || (y == height && coverage > 0))
		{
			if (row.left > row.right)
				row.left = row.right;

			i32 width = row.right - row.left;

			rows.push_back(row);
			if (row.right > dest_rect.right - dest_rect.left)
				dest_rect.right = row.right + dest_rect.left;
			row.offset += width;
			coverage = 0;
			row.left = max_width;
			row.right = 0;
		}
	}
	dest_rect.bottom = dest_rect.top + rows.size();
}

inline u16 convert_pixel(t_int_pixel const* pixel)
{
	t_pixel_24 color;

	if (pixel->weight == k_full_weight)
	{
		color.red = pixel->red >> k_full_weight_shift;
		color.green = pixel->green >> k_full_weight_shift;
		color.blue = pixel->blue >> k_full_weight_shift;
	}
	else if (pixel->weight > 0)
	{
		color.red = pixel->red / pixel->weight;
		color.green = pixel->green / pixel->weight;
		color.blue = pixel->blue / pixel->weight;
	}
	return convert_to_16_bit(color);
}

// The offset is that of the first pixel in the data of the layer: two opacities share a byte.
static void convert_line(t_int_pixel const* source, u16* dest, u8* alpha_mask, i32 width,
                         i32 alpha_depth, i32 offset)
{
	t_pixel_24 color; // Unused

	dest += offset;
	switch (alpha_depth)
	{
	case 0:
		while (width-- != 0)
			*dest++ = convert_pixel(source++);
		break;
	case k_alpha_bits:
		alpha_mask += offset >> 1;
		if (offset & 1)
		{
			if (source->alpha > 0)
				*dest = convert_pixel(source);
			*alpha_mask |= (source->alpha >> k_full_weight_shift) << 4;
			alpha_mask++;
			dest++;
			source++;
			width--;
		}

		i32 odd = width & 1;

		width >>= 1;
		while (width-- != 0)
		{
			if (source->alpha > 0)
				*dest = convert_pixel(source);
			*alpha_mask = source->alpha >> k_full_weight_shift;
			dest++;
			source++;
			if (source->alpha > 0)
				*dest = convert_pixel(source);
			*alpha_mask |= (source->alpha >> k_full_weight_shift) << 4;
			alpha_mask++;
			dest++;
			source++;
		}
		if (odd)
		{
			if (source->alpha > 0)
				*dest = convert_pixel(source);
			*alpha_mask = source->alpha >> k_full_weight_shift;
		}
	}
}

// A layer with one bit of transparency gets four, because of its edges.
t_bitmap_layer* scale_bitmap_layer(t_bitmap_layer_24 const& layer, double scale)
{
	i32                       int_scale = scale * k_scale_unit;
	std::vector<t_bitmap_row> rows;
	t_pixel_24 const*         palette = layer.get_palette().begin(); // Never read
	std::vector<t_int_pixel>  scan_line;
	t_screen_rect             rect = layer.get_rect();
	i32                       height = layer.get_height();
	t_screen_rect             dest_rect;

	compute_rows(layer, rows, dest_rect, int_scale);

	i32                            dest_depth = layer.get_alpha_depth();
	t_shared_array<u16> data;
	t_shared_array<u8>  alpha_mask;

	if (rows.size() == 0)
		return new t_bitmap_layer_16(layer.get_name(), dest_rect, 0, NULL, data, alpha_mask);
	if (dest_depth == 1)
		dest_depth = k_alpha_bits;
	scan_line.resize(dest_rect.width());

	t_bitmap_row result_row = rows.back();
	i32          size = result_row.offset + result_row.right - result_row.left;

	data = new u16[size];
	if (dest_depth == k_alpha_bits)
		alpha_mask = new u8[(size + 1) >> 1];

	i32 row_num = 0;
	i32 y = 0;
	i32 start_coverage = (rect.top * int_scale) & (k_scale_unit - 1);
	i32 coverage = start_coverage; // how much of the line of the result the lines read so far fill
	i32 remaining = int_scale;

	if (rows.size() > 0)
		result_row = rows[0];
	memset(scan_line.begin(), 0, scan_line.size() * sizeof(t_int_pixel));

	i32                 amount;
	t_bitmap_row const* source;
	i32                 x;
	i32                 dest_left;

	while (y < height)
	{
		if (remaining + coverage > k_scale_unit)
			amount = k_scale_unit - coverage;
		else
			amount = remaining;

		source = layer.get_row(y);
		x = source->left + rect.left;
		dest_left = ((x * int_scale) >> k_scale_shift) - dest_rect.left;

		if (x < source->right + rect.left)
			draw_scan_line(layer, y, scan_line.begin() + dest_left, int_scale, amount);
		coverage += amount;
		remaining -= amount;
		if (remaining == 0)
		{
			y++;
			remaining = int_scale;
		}
		if (coverage == k_scale_unit || (y == height && coverage > 0))
		{
			t_int_pixel* pixels = scan_line.begin() + result_row.left;
			i32          width = result_row.right - result_row.left;

			assert(result_row.right <= scan_line.size());
			if (width > 0)
			{
				convert_line(pixels, data.get(), alpha_mask.get(), width, dest_depth, result_row.offset);
				memset(pixels, 0, width * sizeof(t_int_pixel));
			}
			row_num++;
			if (row_num < rows.size())
				result_row = rows[row_num];
			coverage = 0;
		}
	}
	return new t_bitmap_layer_16(layer.get_name(), dest_rect, dest_depth, rows.begin(), data, alpha_mask);
}

void scale_group(t_bitmap_group_24 const& group, t_bitmap_group& result, double scale)
{
	t_bitmap_group_24::const_iterator layer;

	result.reserve(group.size());
	for (layer = group.begin(); layer != group.end(); layer++)
		result.push_back(scale_bitmap_layer(*layer, scale));
}
