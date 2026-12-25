// The plan of a creature to do nothing but to defend itself. The computer player only takes
// it if there is no other.
#ifndef COMBAT_AI_DEFEND_ACTION_H
#define COMBAT_AI_DEFEND_ACTION_H

#include "abstract_combat_ai_action.h"

class t_combat_ai_defend_action : public t_abstract_combat_ai_action
{
public:
	t_combat_ai_defend_action(t_battlefield& battlefield)
		: t_abstract_combat_ai_action(battlefield)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);
}; // SIZE(t_combat_ai_defend_action, 0x20)

#endif
