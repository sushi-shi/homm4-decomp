#include "precompiled.h"

#include "game_application.h"

#include "game_time.h"
#include "main_window.h"
#include "mouse_event.h"
#include "mouse_window.h"
#include "music.h"
#include "network_manager.h"
#include "sound.h"
#include "window.h"

#include <stdlib.h>

// The mouse has to rest for so many milliseconds before the help balloon appears.
int const k_help_balloon_delay = 1000;

DATA_AT(0x00abacb8)
static t_counted_ptr<t_mouse_window> g_cursor;

DATA_AT(0x00a6db28)
static bool g_cursor_is_visible = true;

DATA_AT(0x00abacbc)
static t_game_application* g_application = NULL;

DATA_AT(0x00abacc0)
static unsigned long g_help_balloon_time = 0; // the last time that no help balloon was wanted

VA(0x0071d660, 0xb5)
t_game_application::t_game_application()
{
	g_application = this;
}

VA(0x0071d740, 0x100)
t_game_application::~t_game_application()
{
	g_application = NULL;
}

VA(0x0071d840, 0x6)
t_game_application const& t_game_application::get()
{
	return *g_application;
}

VA(0x0071d850, 0x2b)
void t_game_application::update_cursor()
{
	t_screen_point point = get_mouse_screen_position();
	t_window*      window = t_window::get_mouse_window(point);

	update_cursor(window, point);
}

VA(0x0071d880, 0x6)
bool t_game_application::is_cursor_visible()
{
	return g_cursor_is_visible;
}

VA(0x0071d890, 0x24)
void t_game_application::set_cursor_visible(bool visible)
{
	if (visible == g_cursor_is_visible)
		return;
	g_cursor_is_visible = visible;
	if (g_cursor != NULL)
		g_cursor->set_visible(visible);
}

VA(0x0071d8c0, 0x1bf)
void t_game_application::update_cursor(t_window* window, t_screen_point const& point)
{
	t_counted_ptr<t_mouse_window> cursor;
	t_window*                     main_window = t_window::get_main_window();

	if (main_window != NULL && is_point_in_rect(point, main_window->get_screen_rect()))
	{
		if (window == NULL)
			window = t_window::get_modal_window();
		if (window != NULL)
			cursor = window->get_cursor(true);
	}
	if (cursor == g_cursor)
	{
		if (cursor != NULL)
			cursor->move_to_front();
		return;
	}
	if (g_cursor != NULL)
		g_cursor->close(false);
	g_cursor = cursor;
	if (cursor == NULL)
		return;
	cursor->open();
	cursor->set_visible(g_cursor_is_visible);
	cursor->move(cursor->to_parent(point) - cursor->get_hot_spot());
	cursor->move_to_front();
}

VA(0x0071da80, 0x147)
void t_game_application::mouse_move(t_window* window, t_mouse_event& event)
{
	DATA_AT(0x00abacb0)
	static t_counted_ptr<t_window> old_window = NULL;

	if (window != old_window)
	{
		update_cursor(window, event.screen_point);
		if (old_window != NULL && old_window->is_open())
		{
			t_mouse_event old_event = event;

			old_event.point = old_window->to_client(event.screen_point);
			old_window->mouse_leaving(old_window, window, old_event);
		}
	}
	old_window = window;
	if (g_cursor != NULL)
		g_cursor->move(g_cursor->get_parent()->to_client(event.screen_point) - g_cursor->get_hot_spot());
	if (window == NULL)
		t_window::cancel_drag();
	else
		window->mouse_move(event);
}

VA(0x0071dbe0, 0x10)
void t_game_application::close_help_balloon()
{
	t_window::close_help_balloon();
	g_help_balloon_time = get_time();
}

VA(0x0071dbf0, 0x50)
unsigned long t_game_application::idle()
{
	int time_left = k_help_balloon_delay - elapsed_time(g_help_balloon_time);

	if (time_left < 0)
	{
		if (t_window::get_main_window() != NULL && is_cursor_visible())
			t_window::open_help_balloon(get_mouse_screen_position());
		time_left = k_help_balloon_delay;
	}
	return time_left;
}

bool t_game_application::menu_click(int item)
{
	return false;
}

void t_game_application::initialize()
{
}

VA(0x0071dc40, 0x1b)
int t_game_application::run()
{
	g_help_balloon_time = get_time();
	initialize();
	while (true)
		process_message();
	return EXIT_SUCCESS;
}

VA(0x0071dc60, 0x65)
void t_game_application::exit(int code)
{
	clear_music_cache();
	stop_all_sounds();
	t_window::get_main_window()->close();
	destroy_network_manager();
	if (g_cursor != NULL)
	{
		g_cursor->close();
		g_cursor = NULL;
	}
	t_window::close_system();
	::exit(code);
}

// Reads a command line of the form name=value name="value with spaces".
VA(0x0071dcd0, 0x30c)
void t_game_application::create_arguments_map(std::string const& arguments)
{
	char const* position = arguments.c_str();
	std::string name;
	std::string value;

	while (*position != 0)
	{
		name = "";
		value = "";
		while (*position == ' ' || *position == '\t')
			position++;
		while (*position != 0 && *position != '=' && *position != ' ' && *position != '\t')
			name += *position++;
		if (*position == '=')
		{
			position++;
			while (*position == ' ' || *position == '\t')
				position++;
			if (*position == '"')
			{
				position++;
				while (*position != 0 && *position != '=' && *position != '"')
					value += *position++;
				if (*position == '"')
					position++;
			}
			else
			{
				while (*position != 0 && *position != '=' && *position != ' ' && *position != '\t')
					value += *position++;
			}
		}
		if (name.size() > 0)
			m_command_line_arguments_map.insert(std::make_pair(name, value));
	}
}
