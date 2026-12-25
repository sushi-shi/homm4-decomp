#include "precompiled.h"

#include "window_background.h"

#include "bitmap_layer_window.h"
#include "button.h"
#include "key_event.h"

#include "va.h"

VA(0x008cd330, 0x117)
t_window_background::t_window_background(t_cached_ptr<t_dialog_box_bitmaps> const& bitmaps, t_window* parent)
	: t_window(k_invisible, parent)
{
	m_bitmaps = bitmaps;
	construct();
}

// Dead in retail (never called):
t_window_background::t_window_background(t_cached_ptr<t_dialog_box_bitmaps> const& bitmaps, t_screen_rect const& rect,
                                         t_window* parent)
	: t_window(k_invisible, parent)
{
	m_bitmaps = bitmaps;
	construct();
	init(rect);
}

VA(0x008cd470, 0x415)
void t_window_background::construct()
{
	t_bitmap_layer const* top_left = m_bitmaps->get_top_left();
	t_bitmap_layer const* top_right = m_bitmaps->get_top_right();
	t_bitmap_layer const* left = m_bitmaps->get_left();
	t_bitmap_layer const* bottom = m_bitmaps->get_bottom();
	t_bitmap_layer const* bottom_left = m_bitmaps->get_bottom_left();
	t_bitmap_layer const* bottom_right = m_bitmaps->get_bottom_right();
	t_bitmap_layer const* right = m_bitmaps->get_right();
	t_bitmap_layer const* top = m_bitmaps->get_top();
	t_screen_rect         top_left_rect = top_left->get_rect();
	t_screen_rect         top_right_rect = top_right->get_rect();
	t_screen_rect         bottom_left_rect = bottom_left->get_rect();
	t_screen_rect         bottom_right_rect = bottom_right->get_rect();
	t_screen_rect         bottom_rect = bottom->get_rect();
	t_screen_rect         left_rect = left->get_rect();
	t_screen_rect         right_rect = right->get_rect();
	t_screen_rect         top_rect = top->get_rect();

	m_extent = get_extent(bottom_right_rect, bottom_rect);
	m_extent = get_extent(m_extent, bottom_left_rect);
	m_extent = get_extent(m_extent, right_rect);
	m_extent = get_extent(m_extent, left_rect);
	m_extent = get_extent(m_extent, top_right_rect);
	m_extent = get_extent(m_extent, top_rect);
	m_extent = get_extent(m_extent, top_left_rect);

	t_bitmap_layer const* layer = m_bitmaps->find("client_area");
	t_screen_rect         rect = layer->get_rect();

	m_border.top = rect.top - m_extent.top;
	m_border.left = rect.left - m_extent.left;
	m_border.right = m_extent.right - rect.right;
	m_border.bottom = m_extent.bottom - rect.bottom;
}

// Dead in retail (never read): bottom and right with their rectangles, and layer_rect.
//
// Evidence: the debug build of 2002 has them, and without them the code is not the game's.
VA(0x008cd890, 0xac4)
void t_window_background::init(t_screen_rect const& screen_rect)
{
	t_screen_point         point;
	t_screen_point         offset;
	t_screen_rect          rect = screen_rect - screen_rect.top_left();
	t_bitmap_layer const*  top_left = m_bitmaps->get_top_left();
	t_bitmap_layer const*  top_right = m_bitmaps->get_top_right();
	t_bitmap_layer const*  bottom = m_bitmaps->get_bottom();
	t_bitmap_layer const*  bottom_left = m_bitmaps->get_bottom_left();
	t_bitmap_layer const*  bottom_right = m_bitmaps->get_bottom_right();
	t_bitmap_layer const*  right = m_bitmaps->get_right();
	t_screen_point         origin;
	t_screen_rect          top_left_rect = top_left->get_rect();
	t_screen_rect          top_right_rect = top_right->get_rect();
	t_screen_rect          bottom_left_rect = bottom_left->get_rect();
	t_screen_rect          bottom_right_rect = bottom_right->get_rect();
	t_screen_rect          bottom_rect = bottom->get_rect(); // Dead in retail (never read)
	t_screen_rect          right_rect = right->get_rect(); // Dead in retail (never read)
	int                    right_edge;
	int                    bottom_edge;
	int                    end;
	t_bitmap_layer const*  layer;
	t_bitmap_layer_window* layer_window;

	origin = m_extent.top_left();
	bottom_edge = rect.bottom - m_extent.height();
	right_edge = rect.right - m_extent.width();

	layer_window = new t_bitmap_layer_window(top_left, -origin, this, true);
	layer_window->move_to_back();
	layer_window = new t_bitmap_layer_window(top_right, t_screen_point(right_edge, 0) - origin, this, true);
	layer_window->move_to_back();
	layer_window = new t_bitmap_layer_window(bottom_left, t_screen_point(0, bottom_edge) - origin, this, true);
	layer_window->move_to_back();
	layer_window = new t_bitmap_layer_window(bottom_right, t_screen_point(right_edge, bottom_edge) - origin, this, true);
	layer_window->move_to_back();

	t_screen_rect window_rect;

	// The left edge, from the top to the bottom. The last piece ends where the corner begins.
	layer = m_bitmaps->get_left();
	point.x = 0;
	point.y = top_left_rect.bottom;
	end = bottom_left_rect.top + bottom_edge;
	offset = t_screen_point(0, layer->get_rect().top);
	offset += origin;
	layer_window = 0;
	while (point.y < end)
	{
		layer_window = new t_bitmap_layer_window(layer, point - offset, this, true);
		layer_window->move_to_back();
		point.y += layer->get_height();
	}
	if (layer_window != 0)
	{
		window_rect = to_client(layer_window->get_screen_rect());
		window_rect.bottom = bottom_left_rect.top + bottom_edge - origin.y;
		layer_window->move(window_rect, true);
	}

	// The right edge.
	layer = m_bitmaps->get_right();
	point.x = right_edge;
	point.y = top_right_rect.bottom;
	end = bottom_right_rect.top + bottom_edge;
	offset = t_screen_point(0, layer->get_rect().top);
	offset += origin;
	layer_window = 0;
	while (point.y < end)
	{
		layer_window = new t_bitmap_layer_window(layer, point - offset, this, true);
		layer_window->move_to_back();
		point.y += layer->get_height();
	}
	if (layer_window != 0)
	{
		window_rect = to_client(layer_window->get_screen_rect());
		window_rect.bottom = bottom_right_rect.top + bottom_edge - origin.y;
		layer_window->move(window_rect, true);
	}

	// The top edge.
	layer = m_bitmaps->get_top();
	point.y = 0;
	point.x = top_left_rect.right;
	end = top_right_rect.left + right_edge;
	offset = t_screen_point(layer->get_rect().left, 0);
	offset += origin;
	layer_window = 0;
	while (point.x < end)
	{
		layer_window = new t_bitmap_layer_window(layer, point - offset, this, true);
		layer_window->move_to_back();
		point.x += layer->get_width();
	}
	if (layer_window != 0)
	{
		window_rect = to_client(layer_window->get_screen_rect());
		window_rect.right = top_right_rect.left + right_edge - origin.x;
		layer_window->move(window_rect, true);
	}

	// The bottom edge.
	layer = m_bitmaps->get_bottom();
	point.y = bottom_edge;
	point.x = bottom_left_rect.right;
	end = bottom_right_rect.left + right_edge;
	offset = t_screen_point(layer->get_rect().left, 0);
	offset += origin;
	layer_window = 0;
	while (point.x < end)
	{
		layer_window = new t_bitmap_layer_window(layer, point - offset, this, true);
		layer_window->move_to_back();
		point.x += layer->get_width();
	}
	if (layer_window != 0)
	{
		window_rect = to_client(layer_window->get_screen_rect());
		window_rect.right = bottom_right_rect.left + right_edge - origin.x;
		layer_window->move(window_rect, true);
	}

	// The background, cut off at the right and at the bottom.
	t_screen_rect background_rect = m_bitmaps->find("background_rect")->get_rect() - origin;
	t_screen_rect layer_rect; // Dead in retail (never used)

	background_rect.right += right_edge;
	background_rect.bottom += bottom_edge;

	layer = m_bitmaps->get_background();
	offset = layer->get_rect().top_left();
	for (point.y = background_rect.top; point.y < background_rect.bottom; point.y += layer->get_height())
	{
		for (point.x = background_rect.left; point.x < background_rect.right; point.x += layer->get_width())
		{
			layer_window = new t_bitmap_layer_window(layer, point - offset, this, true);
			layer_window->move_to_back();
			window_rect = to_client(layer_window->get_screen_rect());
			if (window_rect.right > background_rect.right)
				window_rect.right = background_rect.right;
			if (window_rect.bottom > background_rect.bottom)
				window_rect.bottom = background_rect.bottom;
			layer_window->move(window_rect, true);
		}
	}
	t_window::init(screen_rect);
}

VA(0x008ce360, 0x283)
void t_window_background::add_close_button(t_button* button, int result)
{
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_window_background::close_click_result), result));
	if (result == 0)
		button->add_hotkey(t_key_event(k_key_escape, 0));
	else if (result == 1)
		button->add_hotkey(t_key_event(k_key_enter, 0));
}

// Dead in retail (never called):
void t_window_background::close_click(t_button* button)
{
	close(true);
}

void t_window_background::close_click_result(t_button* button, int result)
{
	m_modal_result = result;
	close(true);
}

VA(0x008ce5f0, 0xd3)
void t_window_background::open_around(t_screen_rect const& rect)
{
	t_screen_rect  screen_rect;
	t_screen_point offset(get_left_border(), get_top_border());

	screen_rect.left = rect.left - offset.x;
	screen_rect.top = rect.top - offset.y;

	t_window_list::iterator ptr = get_children_begin();
	t_window_list::iterator end = get_children_end();

	for (; ptr != end; ++ptr)
	{
		t_window* child = *ptr;

		child->move_screen_rect(child->get_screen_rect() + offset, true);
	}
	screen_rect.right = rect.right + get_right_border();
	screen_rect.bottom = rect.bottom + get_bottom_border();
	init(screen_rect);
}
