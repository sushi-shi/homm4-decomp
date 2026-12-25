// A picture that Windows can draw as well: a bitmap whose pixels lie in the memory of the program.
#ifndef DIB_SECTION_H
#define DIB_SECTION_H

#include "abstract_bitmap.h"
#include "constructor_failure.h"

#define NOMINMAX // std::numeric_limits<>::max() is used
#include <windows.h>

// The handle is null after a failure. The pitch is the number of bytes from one line to the next.
void construct_dib_section16(int width, int height, int red_mask, int green_mask, int blue_mask, HBITMAP& handle,
                             void*& data_ptr, int& pitch);

template <class t_pixel>
class t_dib_section;

// Pixels of 16 bits have a class of their own, since a mask says which bits belong to a color.
//
// Evidence: the executable has the destructor, and the debug build of 2002 get_handle, among the functions that are no templates.
// The debug build also has a construct_dib_section without masks, for the other pixels. Nothing in the game uses that form.
template <>
class t_dib_section<unsigned short> : public t_abstract_bitmap<unsigned short>
{
public:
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

inline t_dib_section<unsigned short>::t_dib_section(int width, int height, int red_mask, int green_mask, int blue_mask)
{
	void* data_ptr;
	int   pitch;

	construct_dib_section16(width, height, red_mask, green_mask, blue_mask, m_handle, data_ptr, pitch);
	// Evidence: the debug build of October 2002 gives a reason here, "construct_dib_section16() failed".
	if (m_handle == 0)
		throw t_constructor_failure<t_dib_section<unsigned short> >("");
	init(width, height, pitch, static_cast<unsigned short*>(data_ptr));
}

#endif
