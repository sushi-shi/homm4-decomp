// A window that shows a layer of an image and keeps the image in its cache.
#ifndef BITMAP_LAYER_CACHE_WINDOW_H
#define BITMAP_LAYER_CACHE_WINDOW_H

#include "bitmap_layer_window.h"
#include "cached_ptr.h"

class t_bitmap_layer_cache_window : public t_bitmap_layer_window
{
public:
	t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer> const& bitmap, t_screen_point point, t_window* parent,
	                            bool use_layer_origin);

	void set_bitmap(t_cached_ptr<t_bitmap_layer> const& bitmap, bool use_layer_origin);
	void set_bitmap(t_cached_ptr<t_bitmap_layer> const& bitmap, t_screen_point point);

protected:
	t_cached_ptr<t_bitmap_layer> m_cached_bitmap;
}; // SIZE(t_bitmap_layer_cache_window, 0xd0)

#endif
