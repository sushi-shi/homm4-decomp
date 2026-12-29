#include "precompiled.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "game_time.h"
#include "main_window.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "progress_bar.h"

#include <assert.h>

DATA_AT(0x00ac14d8)
static t_bitmap_group_cache g_bitmaps("icons.progress_bar");

// Retail bug: the point is not used. The bar stands where the image has it.
//
// Evidence: `window` as a t_window. With it size and calls are those of the debug build, and
// Complete, the Chinese edition and the programs 2.2, 1.1 and 1.0 have this code. As a
// t_bitmap_layer_window it makes the function 12 tuples cheaper, and none of the five has that.
VA(0x007e8170, 0x4d7)
t_progress_bar::t_progress_bar(t_screen_point point, t_window* parent, char const* bar_name)
	: t_window(k_invisible, parent)
{
	t_bitmap_layer* layer;
	t_window*       window; // the parent keeps each of them
	t_screen_point  origin(0, 0);
	t_screen_rect   rect;

	m_bitmaps = g_bitmaps.get();
	layer = m_bitmaps->find(bar_name);
	assert(layer != NULL);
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
	m_last_paint_time = get_time();
	init(m_bitmaps->get_rect());
}

static int const k_paint_delay = 100; // between two pictures, in milliseconds

VA(0x007e8740, 0x99)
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
	if (elapsed_time(m_last_paint_time) > k_paint_delay)
	{
		::paint_windows();
		m_last_paint_time = get_time();
	}
}
