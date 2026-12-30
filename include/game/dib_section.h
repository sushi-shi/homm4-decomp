// A picture that Windows can draw as well: a bitmap whose pixels lie in the memory of the program.
#ifndef DIB_SECTION_H
#define DIB_SECTION_H

#include "abstract_bitmap.h"
#include "constructor_failure.h"

#define NOMINMAX // std::numeric_limits<>::max() is used
#include <windows.h>

// The handle is null after a failure. The pitch is the number of bytes from one line to the next.
// pixel_size is the number of bytes of one pixel.
void construct_dib_section(int width, int height, unsigned int pixel_size, HBITMAP& handle, void*& data_ptr,
                           int& pitch);
void construct_dib_section16(int width, int height, int red_mask, int green_mask, int blue_mask, HBITMAP& handle,
                             void*& data_ptr, int& pitch);

template <class t_pixel>
class t_dib_section;

// Pixels of 16 bits have a class of their own, since a mask says which bits belong to a color.
//
// Evidence: the executable has the destructor, and the debug build get_handle, among the functions
// that are no templates.
template <>
class t_dib_section<unsigned short> : public t_abstract_bitmap<unsigned short>
{
public:
	// Without masks, each color has five bits.
	//
	// Dead in retail (never called): the campaign editor uses it.
	//
	// Evidence: our text gives every byte of it there.
	t_dib_section(int width, int height);
	t_dib_section(int width, int height, int red_mask, int green_mask, int blue_mask);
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

inline t_dib_section<unsigned short>::t_dib_section(int width, int height)
{
	void* data_ptr;
	int   pitch;

	construct_dib_section(width, height, sizeof(unsigned short), m_handle, data_ptr, pitch);
	if (m_handle == NULL)
		throw t_constructor_failure<t_dib_section<unsigned short> >("");
	init(width, height, pitch, static_cast<unsigned short*>(data_ptr));
}

inline t_dib_section<unsigned short>::t_dib_section(int width, int height, int red_mask, int green_mask, int blue_mask)
{
	void* data_ptr;
	int   pitch;

	construct_dib_section16(width, height, red_mask, green_mask, blue_mask, m_handle, data_ptr, pitch);
	// Evidence: the debug build gives a reason here, "construct_dib_section16() failed".
	if (m_handle == NULL)
		throw t_constructor_failure<t_dib_section<unsigned short> >("");
	init(width, height, pitch, static_cast<unsigned short*>(data_ptr));
}

#endif
