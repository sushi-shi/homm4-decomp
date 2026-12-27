#include "precompiled.h"

#include "override_input_handler.h"

#include "platform/keys.h"
#include "platform/window.h"
#include "windows_game.h"

t_override_input::t_override_input()
	: m_handler(0)
{
	common_constructor();
}

// Never called: only some of the input calls the handler.
t_override_input::t_override_input(std::vector<bool> const& flags)
{
	common_constructor();

	int size = flags.size();

	if (size > 0 && flags[0] != true)
		m_keys_call_handler = false;
	if (size > 1 && flags[1] != true)
		m_mouse_calls_handler = false;
	if (size > 2 && flags[2] != true)
		m_characters_call_handler = false;
}

void t_override_input::common_constructor()
{
	m_keys_call_handler = true;
	m_mouse_calls_handler = true;
	m_characters_call_handler = true;

	t_mouse_event_handler handler;
	t_mouse_event_handler non_handler;

	handler = bound_handler(*this, &t_override_input::mouse_event);
	non_handler = bound_handler(*this, &t_override_input::non_handled_mouse_event);
	set_left_button_down_handler(non_handler);
	set_left_button_up_handler(handler);
	set_left_button_double_clicked_handler(handler);
	set_right_button_down_handler(non_handler);
	set_right_button_up_handler(handler);
	set_right_button_double_clicked_handler(handler);

	t_key_pressed_handler key_handler;

	key_handler = bound_handler(*this, &t_override_input::key_event);
	set_key_pressed_handler(key_handler);

	t_char_pressed_handler char_handler;

	char_handler = bound_handler(*this, &t_override_input::char_event);
	set_char_pressed_handler(char_handler);
}

t_override_input::~t_override_input()
{
	set_left_button_down_handler(0);
	set_left_button_up_handler(0);
	set_left_button_double_clicked_handler(0);
	set_right_button_down_handler(0);
	set_right_button_up_handler(0);
	set_right_button_double_clicked_handler(0);
	set_key_pressed_handler(0);
	set_char_pressed_handler(0);
}

void t_override_input::char_event(char* character, bool* handled)
{
	if (m_characters_call_handler)
		m_handler();
	*handled = true;
}

void t_override_input::key_event(t_key_code* code, bool* handled)
{
	if (m_keys_call_handler)
		m_handler();
	*handled = true;
}

void t_override_input::mouse_event(t_mouse_event* event, bool* handled)
{
	if (m_mouse_calls_handler)
		m_handler();
	*handled = true;
}

void t_override_input::non_handled_mouse_event(t_mouse_event* event, bool* handled)
{
	*handled = true;
}

t_key_event::t_key_event(char character, unsigned int modifiers)
{
	code = character;

	bool control = (modifiers & k_control_modifier) > 0;
	bool alt = (modifiers & k_alt_modifier) > 0;
	bool shift = (modifiers & k_shift_modifier) > 0;

	control_key = control;
	alt_key = alt;
	shift_key = shift;
}

t_key_event::t_key_event(t_key_code key_code, unsigned int modifiers)
{
	code = key_code;

	bool control = (modifiers & k_control_modifier) > 0;
	bool alt = (modifiers & k_alt_modifier) > 0;
	bool shift = (modifiers & k_shift_modifier) > 0;

	control_key = control;
	alt_key = alt;
	shift_key = shift;
}

t_key_event::~t_key_event()
{
}

bool t_key_event::check_key_event(t_key_event const& other) const
{
	if (code == other.code && control_key == other.control_key && alt_key == other.alt_key && shift_key == other.shift_key)
		return true;
	return false;
}

bool t_key_event::check_key_event(char character, unsigned int modifiers) const
{
	return check_key_event(static_cast<t_key_code>(character), modifiers);
}

bool t_key_event::check_key_event(t_key_code key_code, unsigned int modifiers) const
{
	bool control = (modifiers & k_control_modifier) > 0;
	bool alt = (modifiers & k_alt_modifier) > 0;
	bool shift = (modifiers & k_shift_modifier) > 0;

	if (code == key_code && control_key == control && alt_key == alt && shift_key == shift)
		return true;
	return false;
}

unsigned int build_extended_key_flags()
{
	unsigned int modifiers = 0;

	if (platform::is_key_down(VK_CONTROL))
		modifiers |= k_control_modifier;
	if (platform::is_key_down(VK_MENU))
		modifiers |= k_alt_modifier;
	if (platform::is_key_down(VK_SHIFT))
		modifiers |= k_shift_modifier;
	return modifiers;
}

bool check_hotkeys(std::vector<t_key_event> const& hotkeys, t_key_event const& event)
{
	std::vector<t_key_event>::const_iterator hotkey;

	for (hotkey = hotkeys.begin(); hotkey != hotkeys.end(); hotkey++)
	{
		if (hotkey->check_key_event(event))
			return true;
	}
	return false;
}
