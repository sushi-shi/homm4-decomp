#include "precompiled.h"

#include "bitmap_layer_cache_window.h"

t_bitmap_layer_cache_window::t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer> const& bitmap, t_screen_point point,
                                                         t_window* parent, bool use_layer_origin)
	: t_bitmap_layer_window(bitmap.get(), point, parent, use_layer_origin), m_cached_bitmap(bitmap)
{
}

void t_bitmap_layer_cache_window::set_bitmap(t_cached_ptr<t_bitmap_layer> const& bitmap, bool use_layer_origin)
{
	t_bitmap_layer_window::set_bitmap(bitmap.get(), use_layer_origin);
	m_cached_bitmap = bitmap;
}

// Never called.
void t_bitmap_layer_cache_window::set_bitmap(t_cached_ptr<t_bitmap_layer> const& bitmap, t_screen_point point)
{
	t_bitmap_layer_window::set_bitmap(bitmap.get(), point);
	m_cached_bitmap = bitmap;
}
