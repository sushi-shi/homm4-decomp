// The effect of an artifact that gives its owner an ability of creatures.
//
// Evidence: in the original this class is defined in front of t_combat (its constructor stands
// first in default_artifacts). So t_base came from a header that has no t_combat:
// artifact_effect.h, while t_combat is in artifact_props.h.
#ifndef ARTIFACT_PROP_ABILITY_H
#define ARTIFACT_PROP_ABILITY_H

#include "artifact_effect.h"
#include "creature_ability.h"

namespace t_artifact_prop
{
	class t_give_ability : public t_base<k_artifact_effect_ability>
	{
	public:
		t_give_ability()
		{
		}
		t_give_ability(t_creature_ability ability, t_artifact_target target)
		{
			m_ability = ability;
			init(target, 0);
		}

		static t_artifact_effect* create();

		virtual bool               accept(t_artifact_effect_visitor& visitor);
		virtual t_artifact_effect* clone() const;
		virtual bool               read(std::streambuf& stream);
		virtual bool               write(std::streambuf& stream) const;

		t_creature_ability get_ability() const
		{
			return m_ability;
		}

	protected:
		t_creature_ability m_ability;
	}; // SIZE(t_give_ability, 0x14)
}

#endif
