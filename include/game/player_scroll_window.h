// The small scroll on the adventure screen with the name of the player whose turn it is.
//
// Evidence: only what the frame uses is declared; the calls are at 0x004a71c0.
#ifndef PLAYER_SCROLL_WINDOW_H
#define PLAYER_SCROLL_WINDOW_H

#include "scroll_window.h"

class t_player;

class t_player_scroll_window : public t_scroll_window
{
public:
	t_player_scroll_window();

	void init(t_screen_point point, t_window* parent, t_player const* player);
	void set_player(t_player const* player);
};

#endif
