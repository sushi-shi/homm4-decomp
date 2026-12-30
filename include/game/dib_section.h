// A picture that Windows can draw as well: a bitmap whose pixels lie in the memory of the program.
#ifndef DIB_SECTION_H
#define DIB_SECTION_H

#include "fixed_ints.h"
#include "abstract_bitmap.h"
#include "constructor_failure.h"

#define NOMINMAX // std::numeric_limits<>::max() is used
#include <windows.h>

// The handle is null after a failure. The pitch is the number of bytes from one line to the next.
// pixel_size is the number of bytes of one pixel.
void construct_dib_section(i32 width, i32 height, u32 pixel_size, HBITMAP& handle, void*& data_ptr,
                           i32& pitch);
void construct_dib_section16(i32 width, i32 height, i32 red_mask, i32 green_mask, i32 blue_mask, HBITMAP& handle,
                             void*& data_ptr, i32& pitch);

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
		DeleteObject(m_handle);
	}

	HBITMAP get_handle() const
	{
		return m_handle;
	}

private:
	HBITMAP m_handle;
};

inline t_dib_section<u16>::t_dib_section(i32 width, i32 height)
{
	void* data_ptr;
	i32   pitch;

	construct_dib_section(width, height, sizeof(u16), m_handle, data_ptr, pitch);
	if (m_handle == NULL)
		throw t_constructor_failure<t_dib_section<u16> >("");
	init(width, height, pitch, static_cast<u16*>(data_ptr));
}

inline t_dib_section<u16>::t_dib_section(i32 width, i32 height, i32 red_mask, i32 green_mask, i32 blue_mask)
{
	void* data_ptr;
	i32   pitch;

	construct_dib_section16(width, height, red_mask, green_mask, blue_mask, m_handle, data_ptr, pitch);
	if (m_handle == NULL)
		throw t_constructor_failure<t_dib_section<u16> >("");
	init(width, height, pitch, static_cast<u16*>(data_ptr));
}

#endif
