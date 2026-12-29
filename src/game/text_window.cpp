#include "precompiled.h"

#include "abstract_bitmap.h"
#include "bitmap_group_cache.h"
#include "blacksmith_window.h"
#include "button.h"
#include "convert_16_bit.h"
#include "font.h"
#include "paint_surface.h"
#include "scrollbar.h"
#include "shared_ptr.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "text_window.h"

t_bitmap_group_cache const k_arrow_button_bitmaps("control.button_scroll");

VA(0x008859f0, 0x264)
t_text_window::t_text_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
                             t_pixel_24 const& color, bool scrolls_by_itself, bool start_at_bottom)
	: t_window(k_transparent, parent), m_scrolls_by_itself(scrolls_by_itself), m_font(font), m_text(text),
	  m_start_at_bottom(start_at_bottom), m_scrollbar_is_visible(false)
{
	m_scroll_position = 0;
	m_color = convert_to_16_bit(color);
	m_drop_shadow_color = 0;
	m_justification = k_justify_left;
	m_center_vertical = false;
	m_has_drop_shadow = false;
	m_up_button = NULL;
	m_down_button = NULL;
	m_buttons_are_visible = false;
	init(rect);

	std::string wrapped_text;

	if (m_start_at_bottom)
	{
		int rows = rect.height() / m_font->get_height();

		for (int i = 0; i < rows; i++)
			wrapped_text += "\n";
		wrapped_text += m_text;
		m_text = wrapped_text;
	}
	else
		wrapped_text = m_text;
	m_text_width = m_font->wrap_text(m_wrapped_text, wrapped_text.c_str(), rect.width());
	init_scrollbar();
}

// Retail bug: here and in the next constructor m_scrolls_by_itself gets no value. Only a later text
// that is too high for a window of 60 pixels or more would read it.
VA(0x00885c80, 0x1f5)
t_text_window::t_text_window(t_cached_ptr<t_font>& font, t_screen_point point, t_window* parent, std::string const& text,
                             t_pixel_24 const& color)
	: t_window(k_transparent, parent), m_font(font), m_text(text), m_start_at_bottom(false), m_scrollbar_is_visible(false)
{
	m_scroll_position = 0;
	m_color = convert_to_16_bit(color);
	m_drop_shadow_color = 0;
	m_justification = k_justify_left;
	m_center_vertical = false;
	m_has_drop_shadow = false;
	m_up_button = NULL;
	m_down_button = NULL;
	m_buttons_are_visible = false;
	init(font->get_rect(text.c_str()) + point);
	m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), get_screen_rect().width());
}

VA(0x00885e80, 0x166)
t_text_window::t_text_window(t_cached_ptr<t_font>& font, t_window* parent, char const* text, t_pixel_24 color)
	: t_window(k_transparent, parent), m_font(font), m_text(text), m_start_at_bottom(false), m_scrollbar_is_visible(false)
{
	m_scroll_position = 0;
	m_color = convert_to_16_bit(color);
	m_justification = k_justify_left;
	m_center_vertical = false;
	m_up_button = NULL;
	m_down_button = NULL;
	m_buttons_are_visible = false;
}

// A text that is too high gets a scroll bar, two buttons if the window is low, and nothing
// if it is too low for them.
//
// Retail bug: a text that fits does not go back to its beginning. The rows that the text before it
// was scrolled by stay in m_scroll_position, and paint takes them as pixels now: the new text
// stands that many pixels too high.
VA(0x00885ff0, 0x73f)
void t_text_window::init_scrollbar()
{
	t_screen_rect rect = get_client_rect();
	int           text_height = m_font->get_height() * m_wrapped_text.size();

	m_scroll_range = 0;
	if (rect.height() < text_height && rect.height() >= 100 && rect.width() >= 40)
	{
		if (!m_scrolls_by_itself)
		{
			if (m_scrollbar == NULL)
			{
				m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
				m_scrollbar->set_handler(bound_handler(*this, &t_text_window::slider_change));
			}
			else
				m_scrollbar->set_visible(true);

			t_screen_rect control_rect = rect;

			control_rect.left = rect.width() - m_scrollbar->get_width();
			m_scrollbar->move(control_rect);
			m_scrollbar_is_visible = true;
			m_scrollbar->set_position(0);
			control_rect = rect;
			control_rect.right -= m_scrollbar->get_width() + 8;
			m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), control_rect.width());
		}
		else
			m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), rect.width());
		text_height = m_font->get_wrapped_height(m_text.c_str(), m_text_width);
		m_scroll_position = 0;
		if (!m_scrolls_by_itself)
		{
			int rows = rect.height() / m_font->get_height();
			int text_rows = text_height / m_font->get_height();

			m_scroll_range = text_rows - rows;
			m_scrollbar->set_max_value(m_scroll_range);
			m_scroll_step = m_font->get_wrapped_height(m_text.c_str(), m_text_width) / m_scroll_range;
			m_scrollbar->set_page_size(rows);
		}
		else
		{
			m_scroll_range = text_height - rect.height();
			m_scroll_step = 1;
			m_scrollbar_is_visible = false;
		}
	}
	else if (rect.height() < text_height && rect.height() >= 60)
	{
		if (m_scrollbar != NULL)
			m_scrollbar->set_visible(false);
		m_scrollbar_is_visible = false;
		if (!m_scrolls_by_itself)
		{
			if (m_up_button == NULL && m_down_button == NULL)
			{
				m_up_button = create_blacksmith_button("up", k_arrow_button_bitmaps.get(), this);
				m_down_button = create_blacksmith_button("down", k_arrow_button_bitmaps.get(), this);
				m_up_button->set_click_handler(bound_handler(*this, &t_text_window::button_scroll_up_arrow));
				m_down_button->set_click_handler(bound_handler(*this, &t_text_window::button_scroll_down_arrow));
			}
			else
			{
				m_up_button->set_visible(true);
				m_down_button->set_visible(true);
			}

			t_screen_rect control_rect = rect;

			control_rect.left = rect.width() - m_up_button->get_width();
			m_up_button->move(control_rect.top_left());
			control_rect.top = rect.height() - m_down_button->get_height();
			m_down_button->move(control_rect.top_left());
			m_buttons_are_visible = true;
			control_rect = rect;
			control_rect.right -= m_up_button->get_width();
			m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), control_rect.width());
		}
		text_height = m_font->get_wrapped_height(m_text.c_str(), m_text_width);
		m_scroll_position = 0;
		if (!m_scrolls_by_itself)
		{
			int rows = rect.height() / m_font->get_height();
			int text_rows = text_height / m_font->get_height();

			m_scroll_range = text_rows - rows;
			m_scroll_step = m_font->get_wrapped_height(m_text.c_str(), m_text_width) / m_scroll_range;
		}
		else
		{
			m_scroll_range = text_height - rect.height();
			m_scroll_step = 1;
		}
	}
	else
	{
		if (m_scrollbar != NULL)
			m_scrollbar->set_visible(false);
		m_scrollbar_is_visible = false;
		if (m_up_button != NULL)
			m_up_button->set_visible(false);
		if (m_down_button != NULL)
			m_down_button->set_visible(false);
		m_buttons_are_visible = false;
	}
}

VA(0x00886730, 0x18)
void t_text_window::slider_change(t_scrollbar* scrollbar, int position)
{
	m_scroll_position = scrollbar->get_position();
	invalidate();
}

VA(0x00886750, 0x19)
void t_text_window::button_scroll_up_arrow(t_button* button)
{
	if (m_scroll_position > 0)
		m_scroll_position--;
	invalidate();
}

VA(0x00886770, 0x1f)
void t_text_window::button_scroll_down_arrow(t_button* button)
{
	if (m_scroll_position < m_scroll_range)
		m_scroll_position++;
	invalidate();
}

void t_text_window::on_text_change()
{
}

VA(0x00886790, 0xa0)
void t_text_window::set_font(t_cached_ptr<t_font>& font)
{
	m_font = font;
	m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), get_screen_rect().width());
	invalidate();
	init_scrollbar();
	on_text_change();
}

VA(0x00886830, 0x6c)
void t_text_window::set_text(std::string const& text)
{
	m_text = text;
	m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), get_screen_rect().width());
	invalidate();
	init_scrollbar();
	on_text_change();
}

VA(0x008868a0, 0x208)
void t_text_window::set_wrapped_text(t_string_vector const& text, int width)
{
	std::vector<std::string>::const_iterator ptr;

	m_wrapped_text = text;
	m_text_width = width;
	m_text.erase();
	for (ptr = text.begin(); ptr != text.end(); ++ptr)
	{
		m_text += *ptr;
		m_text += "\n";
	}
	invalidate();
	init_scrollbar();
	on_text_change();
}

VA(0x00886ab0, 0x57)
void t_text_window::set_color(t_pixel_24 color)
{
	m_color = convert_to_16_bit(color);
	invalidate();
}

VA(0x00886b10, 0x62)
void t_text_window::set_drop_shadow(bool enabled, t_pixel_24 const& color)
{
	m_has_drop_shadow = enabled;
	m_drop_shadow_color = convert_to_16_bit(color);
	invalidate();
}

VA(0x00886b80, 0xf2)
t_screen_point t_text_window::get_row_start(int row) const
{
	t_screen_rect  rect = get_client_rect();
	t_screen_point result;

	result.x = 0;
	result.y = row * m_font->get_height();
	if (m_center_vertical)
	{
		int text_height = m_wrapped_text.size() * m_font->get_height();

		if (text_height < rect.height())
			result.y += (rect.height() - text_height) / 2;
	}

	int width = 0;

	if (m_wrapped_text.size() > row)
		width = m_font->get_width(m_wrapped_text[row].c_str());
	switch (m_justification)
	{
		case k_justify_center:
			result.x = (rect.width() - width) / 2;
			break;
		case k_justify_right:
			result.x = rect.width() - width;
			break;
	}
	return result;
}

VA(0x00886c80, 0x2e5)
void t_text_window::paint(t_paint_surface& surface)
{
	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_point                                   origin = -surface.get_rect().top_left();
	t_screen_point                                   point = origin;
	t_screen_point                                   row_point;
	t_screen_rect                                    rect = get_client_rect();
	int                                              text_height = m_wrapped_text.size() * m_font->get_height();
	int                                              first_row;
	int                                              offset;
	int                                              width;

	if (m_center_vertical)
	{
		if (text_height < rect.height())
			point.y += (rect.height() - text_height) / 2;
	}
	row_point = point;
	offset = 0;
	if (m_scrollbar_is_visible)
	{
		first_row = m_scroll_position;
		width = rect.width() - m_scrollbar->get_width();
	}
	else if (m_buttons_are_visible)
	{
		first_row = m_scroll_position;
		width = rect.width() - m_up_button->get_width();
	}
	else
	{
		first_row = m_scroll_position / m_font->get_height();
		offset = m_scroll_position % m_font->get_height();
		width = rect.width();
	}
	for (int i = first_row; i < m_wrapped_text.size(); i++)
	{
		switch (m_justification)
		{
			case k_justify_center:
				point.x = origin.x + (width - m_font->get_width(m_wrapped_text[i].c_str())) / 2;
				break;
			case k_justify_right:
				point.x = origin.x + width - m_font->get_width(m_wrapped_text[i].c_str());
				break;
		}
		if (point.x < origin.x)
			point.x = origin.x;
		row_point = point;
		if (!m_scrollbar_is_visible && !m_buttons_are_visible)
			row_point.y -= offset;
		m_font->draw_to(*bitmap, row_point, m_wrapped_text[i].c_str(), m_color, m_has_drop_shadow, m_drop_shadow_color);
		point.y += m_font->get_height();
	}
}

VA(0x00886f70, 0x4d)
void t_text_window::on_size_change(t_screen_rect const& rect)
{
	m_text_width = m_font->wrap_text(m_wrapped_text, m_text.c_str(), rect.width());
	init_scrollbar();
	on_text_change();
}

VA(0x00886fc0, 0x31)
int t_text_window::get_text_height() const
{
	return m_wrapped_text.size() * m_font->get_height();
}

static int const k_minimum_delay = 50; // between two calls of on_idle

VA(0x00887000, 0x113)
t_scrolling_text_window::t_scrolling_text_window(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent,
                                                 std::string const& text, t_pixel_24 const& color, int time)
	: t_text_window(font, rect, parent, text, color, true, true), t_idle_processor(0, k_minimum_idle_delay), m_delay(k_minimum_delay),
	  m_time(time)
{
	m_end_handler = NULL;
	m_elapsed_time = 0;
	m_pixel_elapsed_time = 0;
	m_pixel_time = m_time / m_scroll_range;
	if (m_pixel_time > k_minimum_delay)
		m_delay = m_pixel_time;
	else
		m_delay = k_minimum_delay;
	set_delay(m_delay);
}

VA(0x008872b0, 0xf1)
void t_scrolling_text_window::on_idle()
{
	if (m_scroll_position <= m_scroll_range)
	{
		m_pixel_elapsed_time += m_delay;
		if (m_pixel_elapsed_time >= m_pixel_time)
		{
			m_pixel_elapsed_time = 0;
			m_scroll_position++;
			invalidate();
		}
	}
	else
	{
		t_counted_ptr<t_window> self = this; // the handler may close the window

		suspend_idle_processing();
		m_end_handler(this);
		m_end_handler = t_handler_1<t_window*>();
	}
}
