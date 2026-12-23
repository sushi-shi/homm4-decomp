// The adventure map with everything on it, and the state of the game.
//
// Evidence: only the members that the units matched so far use are described. The debug map has the
// names of the functions.
#ifndef ADVENTURE_MAP_H
#define ADVENTURE_MAP_H

#include "abstract_adventure_map.h"
#include "counted_object.h"
#include "shroud_transition_map.h"
#include "uncopyable.h"

class t_adventure_map : public t_abstract_adventure_map, public t_counted_object, private t_uncopyable
{
public:
	virtual ~t_adventure_map();

	// The number of days since the start of the game.
	int get_day() const
	{
		return m_day;
	}
	bool is_game_over() const;

private:
	char m_unknown_10[0xdc];
	int  m_day;
};

#endif
