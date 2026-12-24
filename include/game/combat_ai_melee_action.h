// The computer player's plan to go to a creature and to hit it.
//
// Evidence: partial, only the names of the functions; t_combat_creature keeps a pointer to the plan it follows.
#ifndef COMBAT_AI_MELEE_ACTION_H
#define COMBAT_AI_MELEE_ACTION_H

#include "counted_object.h"

class t_combat_ai;

class t_abstract_combat_ai_action : public t_counted_object
{
public:
	virtual ~t_abstract_combat_ai_action()
	{
	}

	virtual void perform_action() = 0;
	virtual void weigh_action(t_combat_ai const& ai) = 0;
};

class t_combat_ai_melee_action : public t_abstract_combat_ai_action
{
public:
	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);
};

#endif
