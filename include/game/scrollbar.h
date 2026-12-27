// A scrollbar: a button at each end, and between them a thumb that shows the
// position and can be dragged.
#ifndef SCROLLBAR_H
#define SCROLLBAR_H

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "idle_processor.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window.h"

class t_button;
class t_scrollbar_bitmaps;

class t_scrollbar : public t_window, public t_idle_processor
{
public:
	t_scrollbar(t_screen_point point, i32 length, t_window* parent, i32 min_value, i32 max_value, bool is_vertical);
	t_scrollbar(t_screen_point point, i32 length, t_window* parent, i32 min_value, i32 max_value, bool is_vertical,
             t_cached_ptr<t_scrollbar_bitmaps> const& bitmaps);

	void down_button_down_clicked(t_button* button);
	i32  get_max_value() const
	{
		return m_max_value;
	}
	i32 get_position() const
	{
		return m_position;
	}
	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);
	virtual void on_idle();
	void         set_handler(t_handler_2<t_scrollbar*, i32> handler)
	{
		m_handler = handler;
	}
	void set_limits(i32 min_value, i32 max_value);
	void set_max_value(i32 max_value)
	{
		m_max_value = max_value;
	}
	void set_page_size(i32 page_size)
	{
		m_page_size = page_size;
	}
	void set_position(i32 position);
	void up_button_down_clicked(t_button* button);

protected:
	enum t_pressed_button : i32
	{
		k_no_button = -1,
		k_up_button,
		k_down_button
	};

	void         button_released(t_button* button);
	void         drag(t_screen_point point);
	void         init(t_screen_point point, i32 length, i32 min_value, i32 max_value, bool is_vertical,
                   t_cached_ptr<t_scrollbar_bitmaps> const& bitmaps);

	t_cached_ptr<t_scrollbar_bitmaps> m_bitmaps;
	t_screen_rect                     m_rect; // where the thumb moves
	t_handler_2<t_scrollbar*, i32>    m_handler; // gets the new position
	bool                              m_is_dragging;
	t_screen_point                    m_drag_point; // where the mouse holds the thumb
	i32                               m_min_value;
	i32                               m_max_value;
	i32                               m_page_size;
	t_counted_ptr<t_window>           m_thumb; // 0 if there is no room for it
	i32                               m_position;
	bool                              m_is_vertical;
	t_pressed_button                  m_pressed_button;
};

#endif
