// What the game asks Windows for.
#ifndef OPERATING_SYSTEM_INTERFACE_H
#define OPERATING_SYSTEM_INTERFACE_H

#include <windows.h>

class t_operating_system_interface
{
public:
	static HWND      get_game_windows_handle();
	static HINSTANCE get_game_windows_instance();
};

#endif
