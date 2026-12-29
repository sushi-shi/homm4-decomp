// While such an object exists, the windows get no input: a key, a character or a mouse button that
// is released calls the handler instead.
#ifndef OVERRIDE_INPUT_HANDLER_H
#define OVERRIDE_INPUT_HANDLER_H

#include "handler.h"
#include "key_event.h"
#include "mouse_event.h"

#include <vector>

class t_override_input
{
public:
	t_override_input();
	// The flags say what calls the handler: keys, mouse buttons and characters.
	t_override_input(std::vector<bool> const& flags);
	~t_override_input();

	void char_event(char* character, bool* handled);
	void common_constructor();
	void key_event(t_key_code* code, bool* handled);
	void mouse_event(t_mouse_event* event, bool* handled);
	void non_handled_mouse_event(t_mouse_event* event, bool* handled);
	void set_input_handler(t_handler const& handler)
	{
		m_input_handler = handler;
	}

private:
	t_handler m_input_handler;
	bool      m_keys_call_handler;
	bool      m_mouse_calls_handler;
	bool      m_characters_call_handler;
}; // SIZE(t_override_input, 0x8)

// The state of the modifier keys, as t_key_event takes it.
unsigned int build_extended_key_flags();
bool         check_hotkeys(std::vector<t_key_event> const& hotkeys, t_key_event const& event);

#endif
