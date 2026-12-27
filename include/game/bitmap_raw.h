// A picture without transparency: as its file stores it, and in the colors of the screen.
#ifndef BITMAP_RAW_H
#define BITMAP_RAW_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "resource_traits.h"

#include <streambuf>

class t_progress_handler;

class t_bitmap_raw_24 : public t_memory_bitmap<t_pixel_24>
{
public:
	t_bitmap_raw_24();
	~t_bitmap_raw_24();

	bool init(i32 width, i32 height, t_memory_bitmap<t_pixel_32>& bitmap);
	bool read(std::streambuf& stream, t_progress_handler* handler);
	bool write(std::streambuf& stream) const;
};

template <>
class t_resource_traits<t_bitmap_raw_24>
{
public:
	static char const prefix[];
	static char const extension[];
};

class t_bitmap_raw_16 : public t_memory_bitmap<u16>
{
public:
	t_bitmap_raw_16();
	t_bitmap_raw_16(t_bitmap_raw_24 const& bitmap);
	~t_bitmap_raw_16();

	void draw_to(t_screen_rect rect, t_abstract_bitmap<u16>& bitmap, t_screen_point point) const;
};

#endif
