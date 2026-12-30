// The two kinds of players for whom an event can happen. The bits of a filter have this order.
//
// Evidence: the names are ours, the order is that of t_ownable_event of the game.
#ifndef EVENT_PLAYER_TYPE_H
#define EVENT_PLAYER_TYPE_H

enum t_event_player_type
{
	k_event_player_human,
	k_event_player_computer,

	k_event_player_type_count
};

#endif
