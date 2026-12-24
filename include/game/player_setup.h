// What is chosen for a player before a game begins.
//
// Evidence: partial, from create_default_player_setup_vector (0x0076c3c0).
#ifndef PLAYER_SETUP_H
#define PLAYER_SETUP_H

#include <string>
#include <vector>

#include "player_color.h"

class t_map_header;

struct t_player_setup
{
	std::string    name;
	bool           is_human;
	t_player_color color;
	int            alignment; // -1 for a random one
	int            unknown_1c;
};

std::vector<t_player_setup> create_default_player_setup_vector(t_map_header const& header);

#endif
