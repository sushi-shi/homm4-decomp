#include "precompiled.h"
#include "scroll_window.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "clickable_text.h"
#include "main_window.h"
#include "standard_fonts.h"

static t_bitmap_group_cache const k_scroll_bitmaps("adventure.day_scroll");

static i32 const k_step = 20;

t_clickable_text::t_clickable_text(t_cached_ptr<t_font> const& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
                                   t_pixel_24 const& color)
	: t_text_window(font, rect, parent, text, color), m_click_handler(NULL)
{
}

void t_clickable_text::left_button_down(t_mouse_event const& event)
{
	if (m_click_handler != NULL)
		m_click_handler();
}

void t_clickable_text::set_click_handler(t_handler handler)
{
	m_click_handler = handler;
}

t_scroll_window::~t_scroll_window()
{
	if (m_background != NULL)
		m_background->close();
	if (m_text_window != NULL)
		m_text_window->close();
	if (m_right_end != NULL)
		m_right_end->close();
}

t_scroll_window::t_scroll_window()
	: t_idle_processor(1, 66)
{
	m_state = k_state_open;
	m_bitmaps = k_scroll_bitmaps.get();
}

void t_scroll_window::set_click_handler(t_handler handler)
{
	if (m_text_window != NULL)
		m_text_window->set_click_handler(handler);
}

void t_scroll_window::init(t_screen_point const& point, t_window* parent, i32 closed_width)
{
	t_screen_rect  rect;
	t_screen_point origin;

	m_state = k_state_open;

	t_bitmap_layer const* background = m_bitmaps->find("background");

	origin = background->get_rect().top_left();
	rect = background->get_rect() + point;
	m_open_width = rect.width();
	if (closed_width == -1)
		m_closed_width = m_bitmaps->find("left")->get_rect().right - origin.x;
	else
		m_closed_width = closed_width;
	m_background = new t_window(rect, t_window::k_invisible, parent);
	new t_bitmap_layer_window(background, t_screen_point(0, 0), m_background, false);
	rect = m_bitmaps->find("text")->get_rect() - origin;
	m_text_window = new t_clickable_text(get_font(rect.height() / 2), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_text_window->set_center_horizontal();

	t_bitmap_layer const* right_end = m_bitmaps->find("right");

	m_right_end = new t_bitmap_layer_window(right_end, point, parent);
	m_right_end->move_to_front();
}

void t_scroll_window::on_idle()
{
	if (m_state == k_state_open || m_state == k_state_closed)
	{
		suspend_idle_processing();
		return;
	}

	t_screen_rect rect;
	i32           width;
	i32           change;

	rect = m_background->get_screen_rect();
	if (m_state == k_state_closing)
	{
		width = rect.width() - k_step;
		if (width <= m_closed_width)
		{
			width = m_closed_width;
			m_state = k_state_closed;
			on_closed();
		}
	}
	else
	{
		width = rect.width() + k_step;
		if (width >= m_open_width)
		{
			width = m_open_width;
			m_state = k_state_open;
			suspend_idle_processing();
			on_opened();
		}
	}
	change = width - rect.width();
	rect.right = rect.left + width;
	m_background->move_screen_rect(rect, true);
	rect = m_right_end->get_screen_rect();
	rect.left += change;
	rect.right += change;
	m_right_end->move_screen_rect(rect, true);
	paint_windows();
}

void t_scroll_window::on_closed()
{
}

void t_scroll_window::on_opened()
{
}

void t_scroll_window::set_text(std::string const& text)
{
	if (m_text_window != NULL)
		m_text_window->set_text(text);
}

void t_scroll_window::set_color(t_pixel_24 const& color)
{
	if (m_text_window != NULL)
		m_text_window->set_color(color);
}

t_clickable_text* t_scroll_window::get_text_window() const
{
	return m_text_window;
}
