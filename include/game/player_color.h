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
	k_player_gray, // of what no player owns
	k_max_players = k_player_gray, // each has a color of its own
	k_player_color_count
};

// In place of a team: whoever looks sees the darkness only, and none of what lies below.
int const k_team_view_nothing = k_max_players;

// The word for a picture, also for the gray of no player.
extern char const* const k_player_color_keyword[k_player_color_count];

std::string get_player_color_name(t_player_color color);

#endif
