// A key that the user presses or releases, with the state of the keys that modify it.
#ifndef KEY_EVENT_H
#define KEY_EVENT_H

#include "key_code.h"

enum t_key_modifier
{
	k_control_modifier = 1,
	k_alt_modifier = 2,
	k_shift_modifier = 4
};

struct t_key_event
{
	t_key_event(char character, unsigned int modifiers = 0);
	t_key_event(t_key_code key_code, unsigned int modifiers = 0);
	~t_key_event();

	bool check_key_event(t_key_event const& other) const;
	bool check_key_event(char character, unsigned int modifiers = 0) const;
	bool check_key_event(t_key_code key_code, unsigned int modifiers = 0) const;

	int  code; // a t_key_code, or a character
	bool control_key;
	bool alt_key;
	bool shift_key;
}; // SIZE(t_key_event, 0x8)

#endif
