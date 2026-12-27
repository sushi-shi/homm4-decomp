#include "precompiled.h"

#include "bitmap_raw.h"

#include "convert_16_bit.h"
#include "resource_traits.h"
#include "streambuf_operators.h"

char const t_resource_traits<t_bitmap_raw_24>::prefix[] = "bitmap_raw";
char const t_resource_traits<t_bitmap_raw_24>::extension[] = "tga";

namespace
{
	u16 k_bitmap_24_version = 1;
}

t_bitmap_raw_24::t_bitmap_raw_24()
{
}

t_bitmap_raw_24::~t_bitmap_raw_24()
{
}

bool t_bitmap_raw_24::read(std::streambuf& stream, t_progress_handler* handler)
{
	i32 version = get<i32>(stream); // nobody looks at the version
	i32 height = get<i32>(stream);
	i32 width = get<i32>(stream);
	i32 size = get<i32>(stream);

	t_pixel_24* data = get_data_ptr();

	delete[] data;
	data = new t_pixel_24[width * height];
	stream.sgetn(reinterpret_cast<char*>(data), size);
	t_abstract_bitmap<t_pixel_24>::init(width, height, width * sizeof(t_pixel_24), data);
	return true;
}

// Never called.
bool t_bitmap_raw_24::write(std::streambuf& stream) const
{
	i32 height = get_height();
	i32 width = get_width();
	i32 size = width * height * sizeof(t_pixel_24);

	put<u32>(stream, k_bitmap_24_version);
	put<u32>(stream, height);
	put<u32>(stream, width);
	put<u32>(stream, size);

	t_pixel_24 const* data = get_data_ptr();

	stream.sputn(reinterpret_cast<char const*>(data), size);
	return true;
}

// Never called.
bool t_bitmap_raw_24::init(i32 width, i32 height, t_memory_bitmap<t_pixel_32>& bitmap)
{
	if (width <= 0 || height <= 0)
		return false;

	t_memory_bitmap<t_pixel_24>::init(width, height);

	t_pixel_24*       dest = advance_line(get_data_ptr(), 0);
	t_pixel_32 const* source = bitmap.advance_line(bitmap.get_data_ptr(), 0);

	while (height--)
	{
		i32 x = 0;

		while (x < width)
		{
			dest[x].red = source[x].red;
			dest[x].green = source[x].green;
			dest[x].blue = source[x].blue;
			x++;
		}
		dest = advance_line(dest);
		source = bitmap.advance_line(source);
	}
	return true;
}

// Never called.
t_bitmap_raw_16::t_bitmap_raw_16()
{
}

t_bitmap_raw_16::t_bitmap_raw_16(t_bitmap_raw_24 const& bitmap)
{
	i32 width = bitmap.get_width();
	i32 height = bitmap.get_height();

	if (height <= 0 || width <= 0)
		return;

	init(width, height);

	t_pixel_24 const* source = bitmap.advance_line(bitmap.get_data_ptr(), 0);
	u16*   dest = advance_line(get_data_ptr(), 0);

	while (height--)
	{
		i32 x = 0;

		while (x < width)
		{
			dest[x] = convert_to_16_bit(source[x].red, source[x].green, source[x].blue);
			x++;
		}
		source = bitmap.advance_line(source);
		dest = advance_line(dest);
	}
}

t_bitmap_raw_16::~t_bitmap_raw_16()
{
}

void t_bitmap_raw_16::draw_to(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point) const
{
	draw(bitmap, point, *this, rect);
}
