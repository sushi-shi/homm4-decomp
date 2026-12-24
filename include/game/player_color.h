// The colors of the players.
#ifndef PLAYER_COLOR_H
#define PLAYER_COLOR_H

#include <string>

enum t_player_color
{
	k_player_none = -1,
	k_player_red,
	k_player_blue,
	k_player_green,
	k_player_orange,
	k_player_purple,
	k_player_teal,
	k_player_color_count,
	k_player_gray = k_player_color_count, // of what no player owns
	k_player_neutral = k_player_gray
};

// The word for a picture, also for the gray of no player.
extern char const* const k_player_color_keyword[k_player_color_count + 1];

std::string get_player_color_name(t_player_color color);

#endif
