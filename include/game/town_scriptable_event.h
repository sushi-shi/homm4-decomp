// The standard events of a town in the campaign editor: Attacked, Captured, Victorious, Entered.
// The names follow the keywords of its texts (town_event_begin_combat_str).
#ifndef TOWN_SCRIPTABLE_EVENT_H
#define TOWN_SCRIPTABLE_EVENT_H

#include "fixed_ints.h"

enum t_town_scriptable_event : i32
{
	k_town_event_begin_combat,
	k_town_event_lose_combat,
	k_town_event_win_combat,
	k_town_event_entered,

	k_town_scriptable_event_count
};

#endif
