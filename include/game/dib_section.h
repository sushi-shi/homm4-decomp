// A picture that Windows could draw as well: a bitmap whose pixels lie in the memory of the program. On Windows the
// system made that memory; here the bitmap makes it itself, in the same shape: the lines are a multiple of four
// bytes long, and the pixels start as zero.
#ifndef DIB_SECTION_H
#define DIB_SECTION_H

#include "abstract_bitmap.h"

template <class t_pixel>
class t_dib_section;

// Pixels of 16 bits have a class of their own, since a mask says which bits belong to a color.
template <>
class t_dib_section<unsigned short> : public t_abstract_bitmap<unsigned short>
{
public:
	// Without masks, each color has five bits.
	//
	// Never called: the campaign editor uses it.
	t_dib_section(int width, int height);
	t_dib_section(int width, int height, int red_mask, int green_mask, int blue_mask);
	~t_dib_section()
	{
		delete[] get_data_ptr();
	}

private:
	void construct(int width, int height);
};

inline void t_dib_section<unsigned short>::construct(int width, int height)
{
	int bytes_per_line = width * sizeof(unsigned short) + 3;
	int pitch = bytes_per_line - (bytes_per_line & 3);

	init(width, height, pitch, new unsigned short[pitch / sizeof(unsigned short) * height]());
}

inline t_dib_section<unsigned short>::t_dib_section(int width, int height)
{
	construct(width, height);
}

inline t_dib_section<unsigned short>::t_dib_section(int width, int height, int red_mask, int green_mask, int blue_mask)
{
	construct(width, height);
}

#endif
