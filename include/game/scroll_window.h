// A small scroll that can close and open again, with a line of text. Its text changes while it is closed.
//
// Evidence: only what the units matched so far use is declared; the members are those of the constructor (0x0083a140),
// the destructor and on_idle.
#ifndef SCROLL_WINDOW_H
#define SCROLL_WINDOW_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_object.h"
#include "counted_ptr.h"
#include "handler.h"
#include "idle_processor.h"
#include "pixel_24.h"
#include "screen_point.h"
#include "window.h"

#include <string>

class t_clickable_text;

class t_scroll_window : public t_idle_processor, public t_counted_object
{
public:
	t_scroll_window();
	virtual ~t_scroll_window();

	t_clickable_text* get_text_window() const;
	void              init(t_screen_point const& point, t_window* parent, int closed_width); // -1: the width of the image
	void              set_click_handler(t_handler handler);
	void              set_color(t_pixel_24 const& color);
	void              set_text(std::string const& text);

protected:
	enum t_state
	{
		k_state_open,
		k_state_closing,
		k_state_opening,
		k_state_closed
	};

	virtual void on_idle();
	virtual void on_closed()
	{
	}
	virtual void on_opened()
	{
	}

	t_cached_ptr<t_bitmap_group>    m_bitmaps;
	t_counted_ptr<t_window>         m_right_end;
	int                             m_closed_width;
	int                             m_open_width;
	t_state                         m_state;
	t_counted_ptr<t_clickable_text> m_text_window;
	t_counted_ptr<t_window>         m_background;
};

#endif
