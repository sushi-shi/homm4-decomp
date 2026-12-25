// The standard events of a hero in the campaign editor: Encountered, Defeated, Victorious. The
// names follow the keywords of its texts (hero_event_begin_combat_str). Defeated also runs for a
// hero who died in a battle that the army won.
//
// Evidence: hero_events has no copy of k_pi, so it does not read hero.h. The name of the header is
// ours.
#ifndef HERO_SCRIPTABLE_EVENT_H
#define HERO_SCRIPTABLE_EVENT_H

enum t_hero_scriptable_event
{
	k_hero_event_begin_combat,
	k_hero_event_lose_combat,
	k_hero_event_win_combat,
	k_hero_scriptable_event_count
};

#endif
