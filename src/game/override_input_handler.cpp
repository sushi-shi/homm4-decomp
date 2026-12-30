#include "precompiled.h"

#include "override_input_handler.h"

#include <windows.h>

#include "windows_game.h"

VA(0x007d24e0, 0x42)
t_override_input::t_override_input()
	: m_input_handler(NULL)
{
	common_constructor();
}

// What can call the handler, as places of the flags. The names are ours.
enum
{
	k_key_input,
	k_mouse_input,
	k_character_input
};

// Dead in retail (never called): only some of the input calls the handler.
t_override_input::t_override_input(std::vector<bool> const& flags)
{
	common_constructor();

	int size = flags.size();

	if (size > k_key_input && flags[k_key_input] != true)
		m_keys_call_handler = false;
	if (size > k_mouse_input && flags[k_mouse_input] != true)
		m_mouse_calls_handler = false;
	if (size > k_character_input && flags[k_character_input] != true)
		m_characters_call_handler = false;
}

VA(0x007d2530, 0x260)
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

VA(0x007d2790, 0xe0)
t_override_input::~t_override_input()
{
	set_left_button_down_handler(NULL);
	set_left_button_up_handler(NULL);
	set_left_button_double_clicked_handler(NULL);
	set_right_button_down_handler(NULL);
	set_right_button_up_handler(NULL);
	set_right_button_double_clicked_handler(NULL);
	set_key_pressed_handler(NULL);
	set_char_pressed_handler(NULL);
}

VA(0x007d2870, 0x34)
void t_override_input::char_event(char* character, bool* handled)
{
	if (m_characters_call_handler)
		m_input_handler();
	*handled = true;
}

VA(0x007d28b0, 0x34)
void t_override_input::key_event(t_key_code* code, bool* handled)
{
	if (m_keys_call_handler)
		m_input_handler();
	*handled = true;
}

VA(0x007d28f0, 0x34)
void t_override_input::mouse_event(t_mouse_event* event, bool* handled)
{
	if (m_mouse_calls_handler)
		m_input_handler();
	*handled = true;
}

VA(0x007d2930, 0xa)
void t_override_input::non_handled_mouse_event(t_mouse_event* event, bool* handled)
{
	*handled = true;
}

VA(0x007d2940, 0x2b)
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

VA(0x007d2970, 0x2a)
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

// Evidence: folded with other empty functions at 0x0040f600.
t_key_event::~t_key_event()
{
}

// Evidence: retail keeps no copy of its own, check_hotkeys has it inline.
bool t_key_event::check_key_event(t_key_event const& other) const
{
	if (code == other.code && control_key == other.control_key && alt_key == other.alt_key && shift_key == other.shift_key)
		return true;
	return false;
}

VA(0x007d29a0, 0x40)
bool t_key_event::check_key_event(char character, unsigned int modifiers) const
{
	return check_key_event(static_cast<t_key_code>(character), modifiers);
}

VA(0x007d29e0, 0x3f)
bool t_key_event::check_key_event(t_key_code key_code, unsigned int modifiers) const
{
	bool control = (modifiers & k_control_modifier) > 0;
	bool alt = (modifiers & k_alt_modifier) > 0;
	bool shift = (modifiers & k_shift_modifier) > 0;

	if (code == key_code && control_key == control && alt_key == alt && shift_key == shift)
		return true;
	return false;
}

VA(0x007d2a20, 0x35)
unsigned int build_extended_key_flags()
{
	unsigned int modifiers = 0;

	if (GetKeyState(VK_CONTROL) < 0)
		modifiers |= k_control_modifier;
	if (GetKeyState(VK_MENU) < 0)
		modifiers |= k_alt_modifier;
	if (GetKeyState(VK_SHIFT) < 0)
		modifiers |= k_shift_modifier;
	return modifiers;
}

VA(0x007d2a60, 0x4e)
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
