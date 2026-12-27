// The keys of the keyboard, with the codes that Windows gives them.
#ifndef KEY_CODE_H
#define KEY_CODE_H

#include "fixed_ints.h"

enum t_key_code : i32
{
	k_key_none = -1,
	k_key_backspace = 8,
	k_key_tab = 9,
	k_key_enter = 13,
	k_key_escape = 27,
	k_key_page_up = 33,
	k_key_page_down,
	k_key_end,
	k_key_home,
	k_key_left,
	k_key_up,
	k_key_right,
	k_key_down,
	k_key_insert = 45,
	k_key_delete,
	k_keypad_0 = 96,
	k_keypad_1,
	k_keypad_2,
	k_keypad_3,
	k_keypad_4,
	k_keypad_5,
	k_keypad_6,
	k_keypad_7,
	k_keypad_8,
	k_keypad_9,
	k_keypad_multiply,
	k_keypad_add,
	k_keypad_subtract,
	k_keypad_decimal,
	k_keypad_divide,
	k_key_f1 = 112,
	k_key_f2,
	k_key_f3,
	k_key_f4,
	k_key_f5,
	k_key_f6,
	k_key_f7,
	k_key_f8,
	k_key_f9,
	k_key_f10,
	k_key_f11,
	k_key_f12
};

#endif
