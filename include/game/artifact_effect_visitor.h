// Goes through the effects of an artifact and gets each one by its class.
#ifndef ARTIFACT_EFFECT_VISITOR_H
#define ARTIFACT_EFFECT_VISITOR_H

class t_artifact;
class t_artifact_effect;

namespace t_artifact_prop
{
	class t_aligned_bonus_base;
	class t_cast_once_in_combat_base;
	class t_combat;
	class t_creature_growth;
	class t_damage_bonus_base;
	class t_give_ability;
	class t_income;
	class t_movement;
	class t_single_spell;
	class t_skill_effect;
	class t_spell_charges_base;
	class t_spell_cost_base;
	class t_spell_list_effect;
	class t_spell_with_attack_base;
}

// Each function returns true to end the visit.
class t_artifact_effect_visitor
{
public:
	t_artifact_effect_visitor()
	{
		m_artifact = NULL;
	}
	virtual ~t_artifact_effect_visitor();

	virtual bool visit(t_artifact_effect& effect);
	virtual bool visit_ability(t_artifact_prop::t_give_ability& effect);
	virtual bool visit_aligned_bonus(t_artifact_prop::t_aligned_bonus_base& effect);
	virtual bool visit_combat(t_artifact_prop::t_combat& effect);
	virtual bool visit_damage(t_artifact_prop::t_damage_bonus_base& effect);
	virtual bool visit_growth(t_artifact_prop::t_creature_growth& effect);
	virtual bool visit_income(t_artifact_prop::t_income& effect);
	virtual bool visit_movement(t_artifact_prop::t_movement& effect);
	virtual bool visit_skill(t_artifact_prop::t_skill_effect& effect);
	virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);
	virtual bool visit_spell_attack(t_artifact_prop::t_spell_with_attack_base& effect);
	virtual bool visit_spell_charges(t_artifact_prop::t_spell_charges_base& effect);
	virtual bool visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect);
	virtual bool visit_spell_list(t_artifact_prop::t_spell_list_effect& effect);
	// Evidence: the name is ours
	virtual bool visit_cast_once(t_artifact_prop::t_cast_once_in_combat_base& effect);

	// The artifact whose effects come now.
	t_artifact const* get_artifact() const
	{
		return m_artifact;
	}
	void set_artifact(t_artifact const* artifact)
	{
		m_artifact = artifact;
	}

protected:
	t_artifact const* m_artifact;
}; // SIZE(t_artifact_effect_visitor, 0x8)

#endif
