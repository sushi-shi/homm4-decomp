#include "precompiled.h"

#include "abstract_bitmap.h"

#include "convert_16_bit.h"
#include "va.h"

#include <string.h>

VA(0x0040b750, 0x81)
void fill(t_abstract_bitmap<unsigned char>& bitmap, t_screen_rect const& rect, unsigned char value)
{
	unsigned char* ptr = bitmap.advance_line(bitmap.get_data_ptr(), rect.top) + rect.left;
	int            height = rect.height();
	int            width = rect.width();

	while (height--)
	{
		memset(ptr, value, width);
		ptr = bitmap.advance_line(ptr);
	}
}

VA(0x0040b7e0, 0x7b)
void fill(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, unsigned short color)
{
	unsigned short* ptr = bitmap.advance_line(bitmap.get_data_ptr(), rect.top) + rect.left;
	int             height = rect.height();
	int             width = rect.width();
	int             skip = bitmap.get_pitch() - width * sizeof(unsigned short);

	while (height--)
	{
		int count = width;

		while (count--)
			*ptr++ = color;
		ptr = bitmap.byte_increment(ptr, skip);
	}
}

// Dead in retail (never called).
void fill(t_abstract_bitmap<t_pixel_24>& bitmap, t_screen_rect const& rect, t_pixel_24 color)
{
	t_pixel_24* ptr = bitmap.advance_line(bitmap.get_data_ptr(), rect.top) + rect.left;
	int         height = rect.height();
	int         width = rect.width();
	int         skip = bitmap.get_pitch() - width * sizeof(t_pixel_24);

	while (height--)
	{
		int count = width;

		while (count--)
			*ptr++ = color;
		ptr = bitmap.byte_increment(ptr, skip);
	}
}

// Dead in retail (never called).
void fill(t_abstract_bitmap<t_pixel_32>& bitmap, t_screen_rect const& rect, t_pixel_32 color)
{
	t_pixel_32* ptr = bitmap.advance_line(bitmap.get_data_ptr(), rect.top) + rect.left;
	int         height = rect.height();
	int         width = rect.width();
	int         skip = bitmap.get_pitch() - width * sizeof(t_pixel_32);

	while (height--)
	{
		int count = width;

		while (count--)
			*ptr++ = color;
		ptr = bitmap.byte_increment(ptr, skip);
	}
}

VA(0x0040b860, 0x100)
void fill(t_abstract_bitmap<unsigned short>& bitmap, t_screen_rect const& rect, unsigned short color, int opacity)
{
	unsigned short* ptr = bitmap.advance_line(bitmap.get_data_ptr(), rect.top) + rect.left;
	int             height = rect.height();
	int             width = rect.width();
	int             skip = bitmap.get_pitch() - width * sizeof(unsigned short);

	while (height--)
	{
		int count = width;

		while (count--)
		{
			*ptr = alpha_blend16(*ptr, color, opacity);
			ptr++;
		}
		ptr = bitmap.byte_increment(ptr, skip);
	}
}

VA(0x0040b960, 0x129)
void draw(t_abstract_bitmap<unsigned short>& dest, t_screen_point const& dest_point,
          t_abstract_bitmap<unsigned short> const& source, t_screen_rect const& source_rect)
{
	t_screen_point offset = dest_point - source_rect.top_left();
	t_screen_rect  dest_rect = source_rect + offset;
	t_screen_point source_point;

	dest_rect = intersection(dest_rect, dest.get_rect());
	source_point = dest_rect.top_left() - offset;

	int width = dest_rect.width();
	int height = dest_rect.height();

	if (height <= 0 || width <= 0)
		return;

	int                   line_size = width * sizeof(unsigned short);
	unsigned short const* source_ptr = source.advance_line(source.get_data_ptr(), source_point.y) + source_point.x;
	unsigned short*       dest_ptr = dest.advance_line(dest.get_data_ptr(), dest_rect.top) + dest_rect.left;

	while (height--)
	{
		memcpy(dest_ptr, source_ptr, line_size);
		source_ptr = source.advance_line(source_ptr);
		dest_ptr = dest.advance_line(dest_ptr);
	}
}
