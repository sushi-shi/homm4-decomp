// Shows the pieces of the map that the obelisks have given to a player.
//
// Evidence: only the constructor and the size are described.
#ifndef PUZZLE_WINDOW_H
#define PUZZLE_WINDOW_H

#include "adventure_frame_listener.h"
#include "window.h"

class t_adventure_frame;
class t_player;

class t_puzzle_window : public t_window, public t_adventure_frame_listener
{
public:
	t_puzzle_window(t_window* parent, t_adventure_frame* frame, t_player* player, int color);

private:
	char m_unknown[0x118 - sizeof(t_window) - sizeof(t_adventure_frame_listener)];
};

#endif
