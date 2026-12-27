// The standard events of a hero in the campaign editor: Encountered, Defeated, Victorious. The
// names follow the keywords of its texts (hero_event_begin_combat_str). Defeated also runs for a
// hero who died in a battle that the army won.
#ifndef HERO_SCRIPTABLE_EVENT_H
#define HERO_SCRIPTABLE_EVENT_H

#include "fixed_ints.h"

enum t_hero_scriptable_event : i32
{
	k_hero_event_begin_combat,
	k_hero_event_lose_combat,
	k_hero_event_win_combat,
	k_hero_scriptable_event_count
};

#endif
