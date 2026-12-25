// The main window, where the mouse is in it and which keys are down.
//
// Evidence: the numbers of the initializers in the debug build. Units that call only
// these functions do not count the map of t_game_application, on which windows_game.h
// depends. The name is ours.
#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <vector>

#include "direction.h"

class t_window;
struct t_screen_point;
struct t_screen_rect;
struct t_window_rect;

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

bool           changing_resolutions();
void           clear_pending_messages();
t_screen_point get_desktop_size();
t_direction    get_key_direction();
t_screen_rect  get_main_window_rect();
void           get_main_window_visible_rects(std::vector<t_screen_rect>& rects);
t_screen_point get_mouse_position(t_window const* window); // in the window
t_screen_point get_mouse_screen_position();
bool           in_full_screen_mode();
bool           is_game_inactive();
void           paint_window(t_window* window, t_screen_point origin, t_screen_rect const& rect);
void           paint_window_transparency(t_window* window, t_screen_point origin, t_window_rect& rect);
void           paint_windows(); // paints what has changed, on the screen
void           process_message();
void           set_resolution(int width, int height, bool repaint, bool full_screen);
void           toggle_fullscreen();

#endif
