// What the game asks of Windows: messages, the mouse and the main window.
#ifndef WINDOWS_GAME_H
#define WINDOWS_GAME_H

#include "handler.h"
#include "key_event.h"
#include "mouse_event.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window_rect.h"

#include <string>
#include <vector>

class t_window;

// Which of the keys that scroll the map are down.
//
// Evidence: the static function get_game_keys (0x008D2440) fills it, the names of the struct and the variable are guesses.
struct t_game_keys
{
	bool up;
	bool down;
	bool left;
	bool right;
	bool down_left; // on the number block
	bool down_right;
	bool up_left;
	bool up_right;
	bool page_up;
	bool page_down;
};

extern t_game_keys g_game_keys;

// A handler sees the event before the windows do and sets the bool to keep it from them.
typedef t_handler_2<t_mouse_event*, bool*> t_mouse_event_handler;
typedef t_handler_2<t_key_code*, bool*>    t_key_pressed_handler;
typedef t_handler_2<char*, bool*>          t_char_pressed_handler;

void                   clear_pending_messages();
t_char_pressed_handler get_char_pressed_handler();
std::string            get_current_folder();
t_key_pressed_handler  get_key_pressed_handler();
void get_left_button_handlers(t_mouse_event_handler& down, t_mouse_event_handler& up, t_mouse_event_handler& double_clicked);
void get_right_button_handlers(t_mouse_event_handler& down, t_mouse_event_handler& up, t_mouse_event_handler& double_clicked);
t_screen_rect get_main_window_rect();
void          get_main_window_visible_rects(std::vector<t_screen_rect>& rects);
t_screen_point get_mouse_position(t_window const* window); // in the window
t_screen_point get_mouse_screen_position();
bool           in_full_screen_mode();
void           paint_windows(); // paints what has changed, on the screen
void          paint_window(t_window* window, t_screen_point origin, t_screen_rect const& rect);
void          paint_window_transparency(t_window* window, t_screen_point origin, t_window_rect& rect);
void          process_message();
void          set_char_pressed_handler(t_char_pressed_handler handler);
void          set_key_pressed_handler(t_key_pressed_handler handler);
void          set_left_button_double_clicked_handler(t_mouse_event_handler handler);
void          set_left_button_down_handler(t_mouse_event_handler handler);
void          set_left_button_handlers(t_mouse_event_handler const& down, t_mouse_event_handler const& up,
                                       t_mouse_event_handler const& double_clicked);
void          set_left_button_up_handler(t_mouse_event_handler handler);
void          set_right_button_double_clicked_handler(t_mouse_event_handler handler);
void          set_right_button_down_handler(t_mouse_event_handler handler);
void          set_right_button_handlers(t_mouse_event_handler const& down, t_mouse_event_handler const& up,
                                        t_mouse_event_handler const& double_clicked);
void          set_right_button_up_handler(t_mouse_event_handler handler);

#endif
