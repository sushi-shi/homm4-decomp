// A window that shows a picture somebody else draws, and the picture itself.
#ifndef BUFFER_WINDOW_H
#define BUFFER_WINDOW_H

#include "fixed_ints.h"
#include "screen_point.h"
#include "shared_ptr.h"
#include "window.h"

template <class t_pixel> class t_abstract_bitmap;
template <class t_pixel> class t_dib_section;

// Copies share the picture.
class t_image_buffer
{
public:
	t_image_buffer();
	t_image_buffer(t_image_buffer const& other);
	t_image_buffer(i32 width, i32 height);
	~t_image_buffer();

	t_image_buffer& operator=(t_image_buffer const& other);

	t_abstract_bitmap<u16>*   get_bitmap() const;
	t_dib_section<u16> const* get_dib_section() const;

private:
	t_shared_ptr<t_dib_section<u16> > m_bitmap;
};

class t_buffer_window : public t_window
{
public:
	t_buffer_window(t_screen_point point, t_window* parent);

	virtual void paint(t_paint_surface& surface);
	// The window takes the size of the picture.
	void set_bitmap(t_image_buffer const& bitmap);

private:
	t_image_buffer m_bitmap;
};

#endif
