// The keys by the numbers and names of Windows' virtual keys, which the game's tables hold. A letter or a digit is
// its upper-case ASCII character. The characters that a key of the same name types have the same number: backspace,
// tab, return and escape.
#ifndef PLATFORM_KEYS_H
#define PLATFORM_KEYS_H

enum
{
	VK_BACK = 0x08,
	VK_TAB = 0x09,
	VK_RETURN = 0x0d,
	VK_SHIFT = 0x10,
	VK_CONTROL = 0x11,
	VK_MENU = 0x12, // Alt
	VK_PAUSE = 0x13,
	VK_CAPITAL = 0x14,
	VK_ESCAPE = 0x1b,
	VK_SPACE = 0x20,
	VK_PRIOR = 0x21, // Page Up
	VK_NEXT = 0x22,  // Page Down
	VK_END = 0x23,
	VK_HOME = 0x24,
	VK_LEFT = 0x25,
	VK_UP = 0x26,
	VK_RIGHT = 0x27,
	VK_DOWN = 0x28,
	VK_INSERT = 0x2d,
	VK_DELETE = 0x2e,
	VK_NUMPAD0 = 0x60,
	VK_NUMPAD1 = 0x61,
	VK_NUMPAD2 = 0x62,
	VK_NUMPAD3 = 0x63,
	VK_NUMPAD4 = 0x64,
	VK_NUMPAD5 = 0x65,
	VK_NUMPAD6 = 0x66,
	VK_NUMPAD7 = 0x67,
	VK_NUMPAD8 = 0x68,
	VK_NUMPAD9 = 0x69,
	VK_MULTIPLY = 0x6a,
	VK_ADD = 0x6b,
	VK_SUBTRACT = 0x6d,
	VK_DECIMAL = 0x6e,
	VK_DIVIDE = 0x6f,
	VK_F1 = 0x70,
	VK_F2 = 0x71,
	VK_F3 = 0x72,
	VK_F4 = 0x73,
	VK_F5 = 0x74,
	VK_F6 = 0x75,
	VK_F7 = 0x76,
	VK_F8 = 0x77,
	VK_F9 = 0x78,
	VK_F10 = 0x79,
	VK_F11 = 0x7a,
	VK_F12 = 0x7b,
	VK_NUMLOCK = 0x90,
	VK_SCROLL = 0x91,
	// The keys of the signs on a US keyboard.
	VK_OEM_1 = 0xba,      // ;:
	VK_OEM_PLUS = 0xbb,   // =+
	VK_OEM_COMMA = 0xbc,  // ,<
	VK_OEM_MINUS = 0xbd,  // -_
	VK_OEM_PERIOD = 0xbe, // .>
	VK_OEM_2 = 0xbf,      // /?
	VK_OEM_3 = 0xc0,      // `~
	VK_OEM_4 = 0xdb,      // [{
	VK_OEM_5 = 0xdc,      // \|
	VK_OEM_6 = 0xdd,      // ]}
	VK_OEM_7 = 0xde       // '"
};

#endif
