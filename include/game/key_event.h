// A key that the user presses or releases, with the state of the keys that modify it.
#ifndef KEY_EVENT_H
#define KEY_EVENT_H

enum t_key_code;

// The modifiers are 1 for the control key, 2 for the alt key and 4 for the shift key.
struct t_key_event
{
	t_key_event(char character, unsigned int modifiers);
	t_key_event(t_key_code code, unsigned int modifiers);
	~t_key_event();

	bool check_key_event(t_key_event const& other) const;
	bool check_key_event(char character, unsigned int modifiers) const;
	bool check_key_event(t_key_code code, unsigned int modifiers) const;

	int  code; // a t_key_code, or a character
	bool control_key;
	bool alt_key;
	bool shift_key;
};

#endif
