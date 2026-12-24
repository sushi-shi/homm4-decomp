#include "precompiled.h"

#include "artifact_cost.h"

#include "artifact.h"
#include "artifact_effect.h"
#include "artifact_effect_visitor.h"
#include "artifact_properties.h"
#include "spell_artifact_cost.h"
#include "va.h"

namespace
{
	// Finds the dearest spell of an artifact.
	class t_cost_visitor : public t_artifact_effect_visitor
	{
	public:
		t_cost_visitor(int cost);

		virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);

		int get_cost() const
		{
			return m_cost;
		}

	private:
		int m_cost;
	};

	// Evidence: the virtual members that the compiler makes stand in front of visit_spell, so the constructor stood there. It is
	// expanded everywhere.
	t_cost_visitor::t_cost_visitor(int cost)
		: m_cost(cost)
	{
	}

	VA(0x005486e0, 0x2e)
	bool t_cost_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
	{
		int cost = get_spell_artifact_cost(get_artifact()->get_icon(), effect.get_level());

		if (cost > m_cost)
			m_cost = cost;
		return false;
	}
}

VA(0x00548710, 0xaf)
int get_artifact_cost(t_artifact const& artifact)
{
	t_cost_visitor visitor(get_cost(artifact.get_icon()));

	artifact.accept(visitor);
	return visitor.get_cost();
}
