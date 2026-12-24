// Something that a creature of the computer player can do in its turn, with a weight that tells how good it is.
//
// Evidence: the names of the functions; the members are those that get_weight (0x005E07D0) and the constructor of the
// action with a spell (0x005DFE00) use.
#ifndef ABSTRACT_COMBAT_AI_ACTION_H
#define ABSTRACT_COMBAT_AI_ACTION_H

#include "counted_object.h"

class t_battlefield;
class t_combat_ai;

class t_abstract_combat_ai_action : public t_counted_object
{
public:
	virtual ~t_abstract_combat_ai_action()
	{
	}

	virtual void perform_action() = 0;
	virtual void weigh_action(t_combat_ai const& ai) = 0;

protected:
	t_battlefield& m_battlefield;
	bool           m_never_use;
	double         m_weight; // not a number as long as nobody has weighed the action
	double         m_random_weight; // a little more, so that the computer does not always do the same
};

#endif
