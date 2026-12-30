// The two kinds of players for whom an event can happen. The bits of a filter in a map have this
// order.
#ifndef EVENT_PLAYER_TYPE_H
#define EVENT_PLAYER_TYPE_H

#include "fixed_ints.h"

enum t_event_player_type : i32
{
	k_event_player_human,
	k_event_player_computer,

	k_event_player_type_count
};

#endif
