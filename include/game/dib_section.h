// A picture that Windows could draw as well: a bitmap whose pixels lie in the memory of the program. On Windows the
// system made that memory; here the bitmap makes it itself, in the same shape: the lines are a multiple of four
// bytes long, and the pixels start as zero.
#ifndef DIB_SECTION_H
#define DIB_SECTION_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"

template <class t_pixel>
class t_dib_section;

// Pixels of 16 bits have a class of their own, since a mask says which bits belong to a color.
template <>
class t_dib_section<u16> : public t_abstract_bitmap<u16>
{
public:
	// Without masks, each color has five bits.
	//
	// Never called: the campaign editor uses it.
	t_dib_section(i32 width, i32 height);
	t_dib_section(i32 width, i32 height, i32 red_mask, i32 green_mask, i32 blue_mask);
	~t_dib_section()
	{
		delete[] get_data_ptr();
	}

private:
	void construct(i32 width, i32 height);
};

inline void t_dib_section<u16>::construct(i32 width, i32 height)
{
	i32 bytes_per_line = width * sizeof(u16) + 3;
	i32 pitch = bytes_per_line - (bytes_per_line & 3);

	init(width, height, pitch, new u16[pitch / sizeof(u16) * height]());
}

inline t_dib_section<u16>::t_dib_section(i32 width, i32 height)
{
	construct(width, height);
}

inline t_dib_section<u16>::t_dib_section(i32 width, i32 height, i32 red_mask, i32 green_mask, i32 blue_mask)
{
	construct(width, height);
}

#endif
