// A picture in the memory of the program that MFC can draw as one of its bitmaps.
//
// Evidence: the class and its bases are in the type information; the name of the file is ours.
#ifndef MFC_DIB_SECTION_H
#define MFC_DIB_SECTION_H

#include "dib_section.h"

template <class t_pixel>
class t_mfc_dib_section : public t_dib_section<t_pixel>, public CBitmap
{
public:
	t_mfc_dib_section(int width, int height);
	~t_mfc_dib_section();
};

template <class t_pixel>
t_mfc_dib_section<t_pixel>::t_mfc_dib_section(int width, int height)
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
