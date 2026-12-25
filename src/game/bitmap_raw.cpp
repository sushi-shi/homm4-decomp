#include "precompiled.h"

#include "bitmap_raw.h"

#include "convert_16_bit.h"
#include "resource_traits.h"
#include "streambuf_operators.h"
#include "va.h"

DATA(0x0097d8f8)
char const t_resource_traits<t_bitmap_raw_24>::prefix[] = "bitmap_raw";
DATA(0x0097d904)
char const t_resource_traits<t_bitmap_raw_24>::extension[] = "tga";

namespace
{
	DATA(0x00a5adac)
	unsigned short k_bitmap_24_version = 1;
}

VA(0x005996b0, 0x17)
t_bitmap_raw_24::t_bitmap_raw_24()
{
}

VA(0x005996f0, 0x1d)
t_bitmap_raw_24::~t_bitmap_raw_24()
{
}

VA(0x00599710, 0x135)
bool t_bitmap_raw_24::read(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned long>(stream); // nobody looks at the version
	int height = get<unsigned long>(stream);
	int width = get<unsigned long>(stream);
	int size = get<unsigned long>(stream);

	t_pixel_24* data = get_data_ptr();

	delete[] data;
	data = new t_pixel_24[width * height];
	stream.sgetn(reinterpret_cast<char*>(data), size);
	t_abstract_bitmap<t_pixel_24>::init(width, height, width * sizeof(t_pixel_24), data);
	return true;
}

// Dead in retail (never called).
bool t_bitmap_raw_24::write(std::streambuf& stream) const
{
	int height = get_height();
	int width = get_width();
	int size = width * height * sizeof(t_pixel_24);

	put<unsigned long>(stream, k_bitmap_24_version);
	put<unsigned long>(stream, height);
	put<unsigned long>(stream, width);
	put<unsigned long>(stream, size);

	t_pixel_24 const* data = get_data_ptr();

	stream.sputn(reinterpret_cast<char const*>(data), size);
	return true;
}

// Dead in retail (never called).
bool t_bitmap_raw_24::init(int width, int height, t_memory_bitmap<t_pixel_32>& bitmap)
{
	if (width <= 0 || height <= 0)
		return false;

	t_memory_bitmap<t_pixel_24>::init(width, height);

	t_pixel_24*       dest = advance_line(get_data_ptr(), 0);
	t_pixel_32 const* source = bitmap.advance_line(bitmap.get_data_ptr(), 0);

	while (height--)
	{
		int x = 0;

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

// Dead in retail (never called).
t_bitmap_raw_16::t_bitmap_raw_16()
{
}

VA(0x00599870, 0x12d)
t_bitmap_raw_16::t_bitmap_raw_16(t_bitmap_raw_24 const& bitmap)
{
	int width = bitmap.get_width();
	int height = bitmap.get_height();

	if (height <= 0 || width <= 0)
		return;

	init(width, height);

	t_pixel_24 const* source = bitmap.advance_line(bitmap.get_data_ptr(), 0);
	unsigned short*   dest = advance_line(get_data_ptr(), 0);

	while (height--)
	{
		int x = 0;

		while (x < width)
		{
			dest[x] = convert_to_16_bit(source[x].red, source[x].green, source[x].blue);
			x++;
		}
		source = bitmap.advance_line(source);
		dest = advance_line(dest);
	}
}

VA(0x005999a0, 0x1d)
t_bitmap_raw_16::~t_bitmap_raw_16()
{
}

VA(0x005999c0, 0x1b)
void t_bitmap_raw_16::draw_to(t_screen_rect rect, t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point) const
{
	draw(bitmap, point, *this, rect);
}
