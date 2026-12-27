#include "precompiled.h"

#include "toggle_button.h"

#include "adventure_sounds.h"
#include "main_window.h"
#include "mouse_event.h"
#include "override_input_handler.h"
#include "sound.h"
#include "sound_configurations.h"

t_toggle_button::t_toggle_button(t_cached_ptr<t_button_bitmaps> const& bitmaps, t_screen_point point, t_window* parent,
                                 bool stays_pressed, std::string const& text)
	: t_button(bitmaps, point, parent, text)
{
	m_stays_pressed = stays_pressed;
	m_is_locked = false;
}

t_toggle_button::t_toggle_button(t_screen_point point, t_window* parent, bool stays_pressed)
	: t_button(point, parent)
{
	m_stays_pressed = stays_pressed;
	m_is_locked = false;
}

bool t_toggle_button::key_down(t_key_event event)
{
	if (m_is_disabled || m_is_locked)
		return false;
	if (m_stays_pressed && m_is_pressed)
		return false;
	if (check_hotkeys(m_hotkeys, event))
	{
		m_is_pressed = !m_is_pressed;
		set_image();
		get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
		m_click_handler(this);
		return true;
	}
	return t_window::key_down(event);
}

void t_toggle_button::left_button_down(t_mouse_event const& event)
{
	if (m_is_disabled || m_is_locked)
		return;
	if (m_stays_pressed && m_is_pressed)
		return;
	m_is_pressed = !m_is_pressed;
	set_image();
	get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
	m_click_handler(this);
}

// The button has done its work when the mouse button went down.
void t_toggle_button::left_button_up(t_mouse_event const& event)
{
}

void t_toggle_button::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	if (is_child(new_window))
		return;
	if (!m_is_locked && m_is_highlighted)
	{
		m_is_highlighted = false;
		set_image();
	}
}

void t_toggle_button::mouse_move(t_mouse_event const& event)
{
	if (m_is_disabled || m_is_highlighted || m_is_locked)
		return;
	if (event.screen_point != get_mouse_screen_position())
		return;
	if (get_drag_object() != 0)
		return;
	m_is_highlighted = true;
	set_image();
}

void t_toggle_button::set_pressed(bool pressed)
{
	if (m_is_pressed == pressed)
		return;
	m_is_pressed = pressed;
	set_image();
	m_click_handler(this);
}
