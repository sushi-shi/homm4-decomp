// The standard events of an army in the campaign editor: Encountered, Defeated, Victorious. The
// names follow the keywords of its texts (army_event_begin_combat_str).
#ifndef ARMY_SCRIPTABLE_EVENT_H
#define ARMY_SCRIPTABLE_EVENT_H

#include "fixed_ints.h"

enum t_army_scriptable_event : i32
{
	k_army_event_begin_combat, // for both armies, before they fight
	k_army_event_lose_combat,
	k_army_event_win_combat,

	k_army_scriptable_event_count
};

#endif
