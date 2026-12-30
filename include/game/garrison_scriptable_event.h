// The standard events of a mine or a garrison in the campaign editor: Attacked, Captured,
// Victorious, Entered. The names follow the keywords of its texts (garrison_event.begin_combat).
#ifndef GARRISON_SCRIPTABLE_EVENT_H
#define GARRISON_SCRIPTABLE_EVENT_H

#include "fixed_ints.h"

enum t_garrison_scriptable_event : i32
{
	k_garrison_event_begin_combat,
	k_garrison_event_lose_combat,
	k_garrison_event_win_combat,
	k_garrison_event_entered,
	k_garrison_scriptable_event_count
};

#endif
