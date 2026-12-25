#include "precompiled.h"

#include "bitmap_layer_cache_window.h"

#include "va.h"

VA(0x00597c10, 0xbd)
t_bitmap_layer_cache_window::t_bitmap_layer_cache_window(t_cached_ptr<t_bitmap_layer> const& bitmap, t_screen_point point,
                                                         t_window* parent, bool use_layer_origin)
	: t_bitmap_layer_window(bitmap.get(), point, parent, use_layer_origin), m_cached_bitmap(bitmap)
{
}

VA(0x00597d90, 0x94)
void t_bitmap_layer_cache_window::set_bitmap(t_cached_ptr<t_bitmap_layer> const& bitmap, bool use_layer_origin)
{
	t_bitmap_layer_window::set_bitmap(bitmap.get(), use_layer_origin);
	m_cached_bitmap = bitmap;
}

// Dead in retail (never called).
void t_bitmap_layer_cache_window::set_bitmap(t_cached_ptr<t_bitmap_layer> const& bitmap, t_screen_point point)
{
	t_bitmap_layer_window::set_bitmap(bitmap.get(), point);
	m_cached_bitmap = bitmap;
}
