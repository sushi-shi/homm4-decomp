// The small scroll on the adventure screen with the name of the player whose turn it is. A
// click opens or closes it.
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

protected:
	void clicked();
}; // SIZE(t_player_scroll_window, 0x44)

#endif
