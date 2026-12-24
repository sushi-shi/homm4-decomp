// What the game asks of Windows: messages, the mouse and the main window.
#ifndef WINDOWS_GAME_H
#define WINDOWS_GAME_H

#include "direction.h"
#include "game_application.h"
#include "handler.h"
#include "key_event.h"
#include "mouse_event.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window_rect.h"

#include <string>
#include <vector>

class t_window;

enum t_game_key
{
	k_game_key_up,
	k_game_key_down,
	k_game_key_left,
	k_game_key_right,
	k_game_key_down_left,
	k_game_key_down_right,
	k_game_key_up_left,
	k_game_key_up_right,
	k_game_key_page_up,
	k_game_key_page_down,
	k_game_key_count
};

extern bool g_game_keys[k_game_key_count];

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
};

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
t_key_pressed_handler get_key_pressed_handler();
t_char_pressed_handler get_char_pressed_handler();

bool changing_resolutions();
void check_menu_item(int id, bool checked);
void clear_pending_messages();
void close_game();
void create_empty_file(std::string const& name);
void enable_menu_item(int id, bool enabled);
void fatal_error(std::string const& message);
std::string get_current_folder();
t_screen_point get_desktop_size();
t_direction get_key_direction();
t_screen_rect get_main_window_rect();
void get_main_window_visible_rects(std::vector<t_screen_rect>& rects);
t_screen_point get_mouse_position(t_window const* window); // in the window
t_screen_point get_mouse_screen_position();
std::string get_product_version();
bool in_full_screen_mode();
void initialize_platform();
bool is_game_inactive();
void load_cheat_menu();
void load_menu_without_cheats();
void paint_window(t_window* window, t_screen_point origin, t_screen_rect const& rect);
void paint_window_transparency(t_window* window, t_screen_point origin, t_window_rect& rect);
void paint_windows(); // paints what has changed, on the screen
void process_message();
bool run_program(std::string const& command_line);
void set_resolution(int width, int height, bool repaint, bool full_screen);
void toggle_fullscreen();

#endif
