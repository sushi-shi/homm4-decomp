// A picture in the memory of the program that MFC can draw as one of its bitmaps.
#ifndef MFC_DIB_SECTION_H
#define MFC_DIB_SECTION_H

#include "fixed_ints.h"
#include "dib_section.h"

template <class t_pixel>
class t_mfc_dib_section : public t_dib_section<t_pixel>, public CBitmap
{
public:
	t_mfc_dib_section(i32 width, i32 height);
	~t_mfc_dib_section();
};

template <class t_pixel>
t_mfc_dib_section<t_pixel>::t_mfc_dib_section(i32 width, i32 height)
	: t_dib_section<t_pixel>(width, height)
{
	Attach(get_handle());
}

// t_dib_section deletes the handle.
template <class t_pixel>
t_mfc_dib_section<t_pixel>::~t_mfc_dib_section()
{
	Detach();
}

#endif
