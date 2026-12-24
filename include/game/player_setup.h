// What was chosen for a player before the game began.
//
// Evidence: t_adventure_map::set_players (0x004cf440) and set_alignment (0x004cf9a0) use the first four members of an
// array with 0x20 bytes for each player; the names of the members are ours.
#ifndef PLAYER_SETUP_H
#define PLAYER_SETUP_H

#include <string>

#include "player_color.h"
#include "town_type.h"

struct t_player_setup
{
	std::string    name;
	bool           is_human;
	t_player_color color;
	t_town_type    alignment; // -1 for a random one
	int            m_unknown_1c;
};

#endif
