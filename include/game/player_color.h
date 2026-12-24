// The colors of the players.
#ifndef PLAYER_COLOR_H
#define PLAYER_COLOR_H

#include <string>

enum t_player_color
{
	k_player_red,
	k_player_blue,
	k_player_green,
	k_player_orange,
	k_player_purple,
	k_player_teal,
	k_player_color_count,
	k_player_neutral = k_player_color_count // the gray of what no player owns
};

std::string get_player_color_name(t_player_color color);

#endif
