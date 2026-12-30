// What was chosen for a player before the game began.
//
// Evidence: t_adventure_map::set_players (0x004cf440) and set_alignment (0x004cf9a0) use the first
// four members of an array with 0x20 bytes for each player; the names of the members are ours.
#ifndef PLAYER_SETUP_H
#define PLAYER_SETUP_H

#include <string>
#include <vector>

#include "player_color.h"
#include "town_type.h"

class t_map_header;

struct t_player_setup
{
	std::string    name;
	bool           is_human;
	t_player_color color;
	t_town_type    alignment; // k_town_none for a random one
	unsigned long  network_id; // of the player who has taken the color, or k_no_network_player
}; // SIZE(t_player_setup, 0x20)

std::vector<t_player_setup> create_default_player_setup_vector(t_map_header const& header);

#endif
