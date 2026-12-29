// What the game does while it waits for input, whatever the operating system is.
#ifndef GAME_APPLICATION_H
#define GAME_APPLICATION_H

#include "string_insensitive_compare.h"

#include <map>
#include <string>

class t_window;
struct t_mouse_event;
struct t_screen_point;

class t_game_application
{
public:
	typedef std::map<std::string, std::string, t_string_insensitive_less> t_argument_map;

	t_game_application();
	virtual ~t_game_application();

	static void                      close_help_balloon();
	void                             create_arguments_map(std::string const& arguments);
	static void                      exit(int code);
	static t_game_application const& get();
	bool                             get_command_line_argument(std::string const& name, std::string& value) const
	{
		t_argument_map::const_iterator argument = m_command_line_arguments_map.find(name);

		if (argument == m_command_line_arguments_map.end())
			return false;
		value = argument->second;
		return true;
	}
	t_argument_map const& get_command_line_arguments_map() const
	{
		return m_command_line_arguments_map;
	}
	// Returns how many milliseconds the caller may wait before the next call.
	virtual unsigned long idle();
	static bool           is_cursor_visible();
	virtual bool          menu_click(int item);
	void                  mouse_move(t_window* window, t_mouse_event& event);
	virtual int           run();
	static void           set_cursor_visible(bool visible);
	static void           update_cursor();
	static void           update_cursor(t_window* window, t_screen_point const& point);

protected:
	virtual void initialize();

	t_argument_map m_command_line_arguments_map; // of the command line
}; // SIZE(t_game_application, 0x14)

#endif
