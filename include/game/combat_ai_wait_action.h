// The plan of a creature to act later in the same turn. The computer player only takes
// it if there is no other.
#ifndef COMBAT_AI_WAIT_ACTION_H
#define COMBAT_AI_WAIT_ACTION_H

#include "abstract_combat_ai_action.h"

class t_combat_ai_wait_action : public t_abstract_combat_ai_action
{
public:
	t_combat_ai_wait_action(t_battlefield& battlefield)
		: t_abstract_combat_ai_action(battlefield)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);
}; // SIZE(t_combat_ai_wait_action, 0x20)

#endif
