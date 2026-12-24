// What the game does while it waits for input, whatever the operating system is.
#ifndef GAME_APPLICATION_H
#define GAME_APPLICATION_H

#include "screen_point.h"

class t_window;

class t_game_application
{
public:
	static void close_help_balloon();
	static void exit(int code);
	static bool is_cursor_visible();
	static void set_cursor_visible(bool visible);
	static void update_cursor();
	static void update_cursor(t_window* window, t_screen_point const& point);
};

#endif
