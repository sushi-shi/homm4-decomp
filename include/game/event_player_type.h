// The two kinds of players for whom an event can happen. The bits of a filter in a map have this
// order.
//
// Evidence: the names are ours. t_ownable_event::read_from_map shows the order.
#ifndef EVENT_PLAYER_TYPE_H
#define EVENT_PLAYER_TYPE_H

enum t_event_player_type
{
	k_event_player_human,
	k_event_player_computer,

	k_event_player_type_count
};

#endif
