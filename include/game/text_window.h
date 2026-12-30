// A window with a text of one font and color. A text that is too long gets a scroll
// bar or scrolls by itself.
#ifndef TEXT_WINDOW_H
#define TEXT_WINDOW_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "idle_processor.h"
#include "pixel_24.h"
#include "string_vector.h"
#include "window.h"

#include <string>

class t_bitmap_group_cache;
class t_button;
class t_font;
class t_scrollbar;

extern t_bitmap_group_cache const k_arrow_button_bitmaps; // up and down, beside a scroll bar

enum t_justification : i32
{
	k_justify_left,
	k_justify_center,
	k_justify_right
};

class t_text_window : public t_window
{
public:
	t_text_window(t_cached_ptr<t_font> const& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
               t_pixel_24 const& color, bool scrolls_by_itself = false, bool start_at_bottom = false);
	t_text_window(t_cached_ptr<t_font> const& font, t_screen_point point, t_window* parent, std::string const& text,
               t_pixel_24 const& color);

	t_cached_ptr<t_font> const& get_font() const
	{
		return m_font;
	}
	std::string get_text() const
	{
		return m_text;
	}
	i32 get_row_count() const
	{
		return m_wrapped_text.size();
	}
	i32          get_scroll_range() const
	{
		return m_scroll_range;
	}
	i32          get_text_height() const;
	virtual void on_size_change(t_screen_rect const& rect);
	virtual void paint(t_paint_surface& surface);
	void         set_center_horizontal(bool center = true)
	{
		if (center)
			m_justification = k_justify_center;
		else
			m_justification = k_justify_left;
	}
	void set_center_vertical(bool center = true)
	{
		m_center_vertical = center;
	}
	void set_color(t_pixel_24 color);
	void set_drop_shadow(bool enabled, t_pixel_24 const& color);
	void set_font(t_cached_ptr<t_font> const& font);
	void set_justification(t_justification justification)
	{
		m_justification = justification;
	}
	void set_right_justified(bool right_justified)
	{
		if (right_justified)
			m_justification = k_justify_right;
		else
			m_justification = k_justify_left;
	}
	virtual void set_scroll_position(i32 position)
	{
		m_scroll_position = position;
	}
	void set_start_at_bottom(bool start_at_bottom)
	{
		m_start_at_bottom = start_at_bottom;
	}
	void set_text(std::string const& text);
	void set_wrapped_text(t_string_vector const& text, i32 width);

protected:
	t_text_window(t_cached_ptr<t_font> const& font, t_window* parent, char const* text, t_pixel_24 color);

	void           button_scroll_down_arrow(t_button* button);
	void           button_scroll_up_arrow(t_button* button);
	t_screen_point get_row_start(i32 row) const;
	void           init_scrollbar();
	virtual void   on_text_change();
	void           slider_change(t_scrollbar* scrollbar, i32 position);

	t_justification            m_justification;
	bool                       m_buttons_are_visible; // they take the place of the scroll bar in a low window
	t_button*                  m_down_button;
	t_button*                  m_up_button;
	bool                       m_center_vertical;
	bool                       m_scrolls_by_itself;
	bool                       m_has_drop_shadow;
	t_cached_ptr<t_font>       m_font;
	std::string                m_text;
	u16             m_color;
	u16             m_drop_shadow_color;
	bool                       m_start_at_bottom;
	t_string_vector            m_wrapped_text;
	i32                        m_text_width;
	t_counted_ptr<t_scrollbar> m_scrollbar;
	bool                       m_scrollbar_is_visible;
	i32                        m_scroll_range;
	i32                        m_scroll_position; // the first row that shows, or a number of pixels
	i32                        m_scroll_step; // Never read
};

// One that moves its text up until all of it has been shown.
class t_scrolling_text_window : public t_text_window, public t_idle_processor
{
public:
	// The time is that of the whole text, in milliseconds.
	t_scrolling_text_window(t_cached_ptr<t_font> const& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
                         t_pixel_24 const& color, i32 time);

	// The handler is called at the end of the text.
	void set_end_handler(t_handler_1<t_window*> handler)
	{
		m_end_handler = handler;
	}
	void set_elapsed_time(i32 time)
	{
		m_elapsed_time = time;
	}

protected:
	virtual void on_idle();

	i32                    m_delay;
	i32                    m_time;
	t_handler_1<t_window*> m_end_handler;
	i32                    m_elapsed_time;       // Never read
	i32                    m_pixel_time;         // the text moves by one pixel after this
	i32                    m_pixel_elapsed_time; // since the text has moved
};

#endif
