// One of the players of a game.
//
// Evidence: only the members that the units matched so far use are described.
#ifndef PLAYER_H
#define PLAYER_H

#include "abstract_grail_data_source.h"
#include "counted_object.h"
#include "player_color.h"

class t_player : public t_abstract_grail_data_source, public t_counted_object
{
public:
	t_player_color get_color() const
	{
		return m_color;
	}
	bool is_computer() const
	{
		return m_is_computer;
	}

private:
	char           m_unknown_c[0x78];
	t_player_color m_color;
	bool           m_is_computer;
};

#endif
