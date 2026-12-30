// Something that a creature of the computer player can do in its turn, with a weight
// that tells how good it is.
#ifndef ABSTRACT_COMBAT_AI_ACTION_H
#define ABSTRACT_COMBAT_AI_ACTION_H

#include <cmath>

#include <limits>
#include <string>

#include "fixed_ints.h"
#include "combat_random_number_generator.h"
#include "counted_object.h"

class t_battlefield;
class t_combat_ai;

class t_abstract_combat_ai_action : public t_counted_object
{
public:
	t_abstract_combat_ai_action(t_battlefield& battlefield)
		: m_battlefield(battlefield), m_never_use(false), m_weight(std::numeric_limits<double>::quiet_NaN()), m_random_weight(0.0)
	{
	}
	t_abstract_combat_ai_action(t_battlefield& battlefield, bool never_use, double weight, i32 id_1, i32 id_2,
                             t_combat_random_purpose purpose)
		: m_battlefield(battlefield), m_never_use(never_use)
	{
		set_weight(weight, id_1, id_2, purpose);
	}

	virtual void perform_action() = 0;
	virtual void weigh_action(t_combat_ai const& ai) = 0;

	bool   get_never_use(t_combat_ai const& ai)
	{
		if (!has_been_weighed())
			weigh_action(ai);
		return m_never_use;
	}
	double get_weight(t_combat_ai const& ai)
	{
		if (!has_been_weighed())
			weigh_action(ai);
		return m_weight + m_random_weight;
	}
	bool   has_been_weighed() const
	{
		return !std::isnan(m_weight);
	}

protected:
	// The ids and the purpose are those of t_combat_random_number_generator.
	void set_weight(double weight, i32 id_1, i32 id_2, t_combat_random_purpose purpose);

	t_battlefield& m_battlefield;
	bool           m_never_use;
	double         m_weight; // not a number as long as nobody has weighed the action
	double         m_random_weight; // meant to be a little more, so that the computer does not always do the same; it is 0
};

#endif
