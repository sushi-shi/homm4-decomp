// The computer player's plan to shoot at a place, so that several creatures are hit.
#ifndef COMBAT_AI_RANGED_AREA_ACTION_H
#define COMBAT_AI_RANGED_AREA_ACTION_H

#include "abstract_combat_ai_action.h"
#include "area_effect_point.h"
#include "counted_ptr.h"

class t_combat_ai_ranged_area_action : public t_abstract_combat_ai_action
{
public:
	t_combat_ai_ranged_area_action(t_battlefield& battlefield, t_counted_ptr<t_area_effect_point> const& target)
		: t_abstract_combat_ai_action(battlefield), m_target(target)
	{
	}

	virtual void perform_action();
	virtual void weigh_action(t_combat_ai const& ai);

protected:
	t_counted_ptr<t_area_effect_point> m_target;
}; // SIZE(t_combat_ai_ranged_area_action, 0x28)

#endif
