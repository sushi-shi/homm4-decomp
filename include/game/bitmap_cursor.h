// A mouse cursor whose picture is one of the layers of an image.
#ifndef BITMAP_CURSOR_H
#define BITMAP_CURSOR_H

#include "bitmap_group.h"
#include "bitmap_group_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "mouse_window.h"

#include <string>

struct t_bitmap_cursor
{
	void create(t_cached_ptr<t_bitmap_group> const& bitmaps);
	void set_frame(std::string const& name);

	t_counted_ptr<t_mouse_window>        window;
	t_counted_ptr<t_bitmap_group_window> bitmap_window;
};

#endif
