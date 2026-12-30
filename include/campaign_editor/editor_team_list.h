// The teams of a map's players. Each is the set of its players' colors.
#ifndef EDITOR_TEAM_LIST_H
#define EDITOR_TEAM_LIST_H

#include <bitset>
#include <streambuf>
#include <vector>

#include "player_color.h"

class t_editor_team : public std::bitset<k_max_players>
{
public:
	t_editor_team(t_player_color color) // of this player alone
	{
		set(color);
	}
};

class t_editor_team_list : public std::vector<std::bitset<k_max_players> >
{
public:
	bool read(std::streambuf& stream);
	bool write(std::streambuf& stream) const;
};

#endif
