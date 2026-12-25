#include "precompiled.h"

#include "progress_bar.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "game_time.h"
#include "main_window.h"

#include <assert.h>

static t_bitmap_group_cache g_bitmaps("icons.progress_bar");

// Retail bug: the point is not used. The bar stands where the image has it.
//
// Ours, not proven: the assignment of origin.
t_progress_bar::t_progress_bar(t_screen_point point, t_window* parent, char const* bar_name)
	: t_window(k_invisible, parent)
{
	t_bitmap_layer*        layer;
	t_bitmap_layer_window* window; // the parent keeps each of them
	t_screen_rect          rect;
	t_screen_point         origin;

	origin = t_screen_point(0, 0);
	m_bitmaps = g_bitmaps.get();
	layer = m_bitmaps->find(bar_name);
	assert(layer != 0);
	m_bar = new t_bitmap_layer_window(layer, origin, this);
	rect = layer->get_rect();
	m_width = rect.width();
	rect.right = rect.left;
	m_bar->move(rect);
	layer = m_bitmaps->find("top");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("bottom");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("left");
	window = new t_bitmap_layer_window(layer, origin, this);
	layer = m_bitmaps->find("right");
	window = new t_bitmap_layer_window(layer, origin, this);
	m_progress = 0;
	m_maximum = 0;
	m_paint_time = get_time();
	init(m_bitmaps->get_rect());
}

void t_progress_bar::update_progress()
{
	t_screen_rect rect = to_client(m_bar->get_screen_rect());
	int           width;

	if (m_maximum == 0 || m_progress <= 0)
		width = 0;
	else if (m_progress > m_maximum)
		width = m_width;
	else
		width = m_width * m_progress / m_maximum;
	if (rect.width() == width)
		return;
	rect.right = rect.left + width;
	m_bar->move(rect);
	if (elapsed_time(m_paint_time) > 100)
	{
		::paint_windows();
		m_paint_time = get_time();
	}
}
