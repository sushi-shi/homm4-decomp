// The computers of a network game: which player of the map sits at which.
#ifndef NETWORK_PLAYER_MAP_H
#define NETWORK_PLAYER_MAP_H

#include <map>

#include "player_color.h"

struct t_player_setup;

class t_network_player_map : public std::map<t_player_color, unsigned long>
{
public:
	t_network_player_map();
	t_network_player_map(t_player_setup const* setups); // the players at other computers than this one

	bool          contains(t_player_color color) const;
	unsigned long get_network_id(t_player_color color) const; // of a player for whom contains() is true
};

#endif
