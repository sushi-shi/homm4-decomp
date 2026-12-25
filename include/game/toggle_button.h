// A button that stays pressed until it is clicked again.
#ifndef TOGGLE_BUTTON_H
#define TOGGLE_BUTTON_H

#include "button.h"

class t_toggle_button : public t_button
{
public:
	t_toggle_button(t_cached_ptr<t_button_bitmaps>& bitmaps, t_screen_point point, t_window* parent, bool stays_pressed,
	                std::string const& text);
	t_toggle_button(t_screen_point point, t_window* parent, bool stays_pressed);

	virtual bool key_down(t_key_event event);
	virtual void left_button_down(t_mouse_event const& event);
	virtual void left_button_up(t_mouse_event const& event);
	virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);
	// A button that is locked takes no input.
	void set_locked(bool locked)
	{
		m_is_locked = locked;
	}
	void set_pressed(bool pressed);

protected:
	bool m_is_locked;     // the button takes no input
	bool m_stays_pressed; // a click does not release the button: only its group does
}; // SIZE(t_toggle_button, 0x17c)

#endif
