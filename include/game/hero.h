// A hero.
//
// Evidence: as for creature_stack.h.
#ifndef HERO_H
#define HERO_H

#include "creature_stack.h"
#include "script_context.h"

// The scripts of a hero that something other than time starts. The names are ours; what the first is for is not known.
enum t_hero_scriptable_event
{
	k_hero_event_unknown_0,
	k_hero_event_killed,
	k_hero_event_battle_won
};

class t_skill;

class t_hero : public t_stack_with_backpack
{
public:
	virtual ~t_hero();

	void execute_script(t_hero_scriptable_event event, t_script_context_hero const& context);

private:
	char m_unknown_74[0x778];
};

#endif
