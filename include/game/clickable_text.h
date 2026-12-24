// A line of text that does something when the user clicks it.
#ifndef CLICKABLE_TEXT_H
#define CLICKABLE_TEXT_H

#include "handler.h"
#include "text_window.h"

class t_clickable_text : public t_text_window
{
public:
	t_clickable_text(t_cached_ptr<t_font>& font, t_screen_rect const& rect, t_window* parent, std::string const& text,
	                 t_pixel_24 const& color)
		: t_text_window(font, rect, parent, text, color, false, false), m_click_handler(0)
	{
	}

	virtual void left_button_down(t_mouse_event const& event);
	virtual void set_click_handler(t_handler handler);

protected:
	t_handler m_click_handler;
};

#endif
