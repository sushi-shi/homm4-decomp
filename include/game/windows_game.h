// The program as Windows sees it, the handlers of the mouse and the keys, and what
// the game asks of Windows.
#ifndef WINDOWS_GAME_H
#define WINDOWS_GAME_H

#include "game_application.h"
#include "handler.h"
#include "key_code.h"

#include <string>

struct t_mouse_event;

// The program as Windows sees it. The game has one object of a class that is derived from it.
class t_windows_game : public t_game_application
{
public:
	// The numbers are those of the resources: the icon, and the accelerators with the menu.
	t_windows_game(std::string const& name, int icon, int menu);

	void                create_window();
	virtual std::string get_main_window_caption() const = 0;
	void                load_menu(int id);

protected:
	std::string m_name; // of the class of the main window
	int         m_icon;
	int         m_menu;
}; // SIZE(t_windows_game, 0x2c)

// A handler sees the event before the windows do and sets the bool to keep it from them.
typedef t_handler_2<t_mouse_event*, bool*> t_mouse_event_handler;
typedef t_handler_2<t_key_code*, bool*>    t_key_pressed_handler;
typedef t_handler_2<char*, bool*>          t_char_pressed_handler;

void set_left_button_down_handler(t_mouse_event_handler handler);
void set_left_button_up_handler(t_mouse_event_handler handler);
void set_left_button_double_clicked_handler(t_mouse_event_handler handler);
void set_right_button_down_handler(t_mouse_event_handler handler);
void set_right_button_up_handler(t_mouse_event_handler handler);
void set_right_button_double_clicked_handler(t_mouse_event_handler handler);
void set_key_pressed_handler(t_key_pressed_handler handler);
void set_char_pressed_handler(t_char_pressed_handler handler);
void set_left_button_handlers(t_mouse_event_handler const& down, t_mouse_event_handler const& up,
                              t_mouse_event_handler const& double_clicked);
void set_right_button_handlers(t_mouse_event_handler const& down, t_mouse_event_handler const& up,
                               t_mouse_event_handler const& double_clicked);
void get_left_button_handlers(t_mouse_event_handler& down, t_mouse_event_handler& up, t_mouse_event_handler& double_clicked);
void get_right_button_handlers(t_mouse_event_handler& down, t_mouse_event_handler& up, t_mouse_event_handler& double_clicked);
t_key_pressed_handler  get_key_pressed_handler();
t_char_pressed_handler get_char_pressed_handler();

void        check_menu_item(int id, bool checked);
void        close_game();
void        create_empty_file(std::string const& name);
void        enable_menu_item(int id, bool enabled);
void        fatal_error(std::string const& message);
std::string get_current_folder();
std::string get_product_version();
void        initialize_platform();
void        load_cheat_menu();
void        load_menu_without_cheats();
bool        run_program(std::string const& command_line);
void        set_hardware_cursor_visible(bool visible);
void        shut_down();

#endif
