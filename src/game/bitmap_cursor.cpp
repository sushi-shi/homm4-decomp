#include "precompiled.h"

#include "bitmap_cursor.h"

#include "bitmap_group.h"
#include "bitmap_group_window.h"
#include "mouse_window.h"

VA(0x0058df40, 0x18c)
void t_bitmap_cursor::create(t_cached_ptr<t_bitmap_group> const& bitmaps)
{
	window = new t_mouse_window(t_screen_point(0, 0));
	window->set_visible(false);
	bitmap_window = new t_bitmap_group_window(bitmaps, t_screen_point(0, 0), 0, window);

	t_bitmap_layer const* hot_spot = bitmaps->find("hot_spot");

	if (hot_spot != NULL)
		window->set_hot_spot(hot_spot->get_rect().top_left());
}

// The layer with the hot spot of a frame has the name of the frame with "_hot_spot" after it.
VA(0x0058e0d0, 0x103)
void t_bitmap_cursor::set_frame(std::string const& name)
{
	bitmap_window->set_frame(name);

	t_bitmap_layer const* hot_spot = bitmap_window->get_bitmaps()->find(name + "_hot_spot");

	if (hot_spot != NULL)
		window->set_hot_spot(hot_spot->get_rect().top_left());
}
