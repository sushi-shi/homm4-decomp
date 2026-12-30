#include "precompiled.h"

#include "check_artifact_influence.h"

#include "artifact.h"
#include "artifact_effect_visitor.h"
#include "artifact_prop_ability.h"
#include "artifact_props.h"
#include "attack.h"
#include "battlefield.h"
#include "can_cast.h"
#include "combat_creature.h"
#include "external_string.h"
#include "hero.h"
#include "magic_mirror.h"
#include "replace_keywords.h"
#include "spell_properties.h"

namespace
{
	typedef t_artifact_prop::t_spell_list_effect::t_spell_list t_spell_set;

	// Collects what the artifacts of one creature do for another one.
	class t_influence_visitor : public t_artifact_effect_visitor
	{
	public:
		t_influence_visitor(t_combat_creature const& source, t_combat_creature const& target, int distance,
		                    t_creature_influence_bonus& bonus);

		virtual bool visit(t_artifact_effect& effect);
		virtual bool visit_ability(t_artifact_prop::t_give_ability& effect);
		virtual bool visit_combat(t_artifact_prop::t_combat& effect);
		virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);
		virtual bool visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect);
		virtual bool visit_spell_list(t_artifact_prop::t_spell_list_effect& effect);

	protected:
		bool check_target(t_artifact_effect& effect) const;

		t_combat_creature const&    m_source;
		t_creature_influence_bonus& m_bonus;
		t_combat_creature const&    m_target;
		int                         m_distance; // Dead in retail (never read)
		bool                        m_friendly;
	};

	// Gives a creature what its own artifacts do.
	class t_artifact_attribute_visitor : public t_artifact_effect_visitor
	{
	public:
		t_artifact_attribute_visitor(t_combat_creature& creature);

		virtual bool visit(t_artifact_effect& effect);
		virtual bool visit_ability(t_artifact_prop::t_give_ability& effect);
		virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);
		virtual bool visit_spell_list(t_artifact_prop::t_spell_list_effect& effect);

	protected:
		t_combat_creature& m_creature;
	};

	// Casts the spells that go with a hit. The amount of such an effect is not looked at.
	class t_spell_attack_visitor : public t_artifact_effect_visitor
	{
	public:
		t_spell_attack_visitor(t_combat_creature& attacker, t_combat_creature& target, bool ranged);

		virtual bool visit_spell_attack(t_artifact_prop::t_spell_with_attack_base& effect);

	protected:
		t_combat_creature& m_attacker;
		t_combat_creature& m_target;
		bool               m_ranged;
	};
}

t_influence_visitor::t_influence_visitor(t_combat_creature const& source, t_combat_creature const& target, int distance,
                                         t_creature_influence_bonus& bonus)
	: m_source(source), m_bonus(bonus), m_target(target)
{
	m_distance = distance;
	m_friendly = source.is_friendly(target);
}

VA(0x005cff30, 0x9c)
bool t_influence_visitor::check_target(t_artifact_effect& effect) const
{
	switch (effect.get_target())
	{
	case k_artifact_target_owner:
		return false;
	case k_artifact_target_enemy_creatures:
		if (m_friendly)
			return false;
		if (m_target.get_hero() != NULL)
			return false;
		break;
	case k_artifact_target_enemy_heroes:
		if (m_friendly)
			return false;
		if (m_target.get_hero() == NULL)
			return false;
		break;
	case k_artifact_target_friendly_creatures:
		if (!m_friendly)
			return false;
		if (m_target.get_hero() != NULL)
			return false;
		break;
	case k_artifact_target_friendly_heroes:
		if (!m_friendly)
			return false;
		if (m_target.get_hero() == NULL)
			return false;
		break;
	}
	return true;
}

VA(0x005cffd0, 0x12e)
bool t_influence_visitor::visit(t_artifact_effect& effect)
{
	if (!check_target(effect))
		return false;

	switch (effect.get_effect())
	{
	case k_artifact_effect_combat_movement:
		m_bonus.movement += effect.get_amount();
		break;
	case k_artifact_effect_creature_attack:
		m_bonus.offense += effect.get_amount();
		break;
	case k_artifact_effect_luck:
		m_bonus.luck += effect.get_amount();
		break;
	case k_artifact_effect_magic_resistance:
		m_bonus.magic_resistance += effect.get_amount();
		break;
	case k_artifact_effect_morale:
		m_bonus.morale += effect.get_amount();
		break;
	case k_artifact_effect_speed:
		m_bonus.speed += effect.get_amount();
		break;
	case k_artifact_effect_logbook:
	{
		t_battlefield const& battlefield = m_target.get_battlefield();

		if (!battlefield.is_sea_battle())
			return false;
		m_bonus.offense += effect.get_amount();
		m_bonus.defense += effect.get_amount();
		break;
	}
	}
	return false;
}

VA(0x005d0100, 0x1c9)
bool t_influence_visitor::visit_ability(t_artifact_prop::t_give_ability& effect)
{
	if (!check_target(effect))
		return false;
	m_bonus.abilities.push_back(effect.get_ability());
	return false;
}

VA(0x005d02d0, 0x30)
bool t_influence_visitor::visit_combat(t_artifact_prop::t_combat& effect)
{
	if (effect.get_effect() != k_artifact_effect_defense)
		return false;
	if (!check_target(effect))
		return false;
	m_bonus.defense += effect.get_amount();
	return false;
}

VA(0x005d0300, 0x1f6)
bool t_influence_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
{
	if (effect.get_effect() != k_artifact_effect_spell)
		return false;
	if (!check_target(effect))
		return false;
	if (!can_affect(effect.get_spell(), m_target))
		return false;
	m_bonus.spells.push_back(effect.get_spell());
	return false;
}

VA(0x005d0500, 0x30)
bool t_influence_visitor::visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect)
{
	if (effect.get_effect() != k_artifact_effect_spell_cost)
		return false;
	if (!check_target(effect))
		return false;
	m_bonus.spell_cost += effect.get_percentage();
	return false;
}

VA(0x005d0530, 0x12b)
bool t_influence_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_immunity)
		return false;
	if (!check_target(effect))
		return false;

	t_spell_set const&          spells = effect.get_spells();
	t_spell_set::const_iterator it;
	t_artifact_spell_immunity   immunity;

	immunity.artifact_name = m_artifact->get_name(true);
	for (it = spells.begin(); it != spells.end(); ++it)
	{
		immunity.spell = *it;
		m_bonus.immunities.push_back(immunity);
	}
	return false;
}

VA(0x005d0660, 0xbf)
void check_artifact_influence(t_combat_creature const& source, t_combat_creature const& target, int distance,
                              t_creature_influence_bonus& bonus)
{
	t_hero const* hero = source.get_hero();

	if (hero == NULL)
		return;

	t_influence_visitor visitor(source, target, distance, bonus);

	hero->accept(visitor);
}

t_artifact_attribute_visitor::t_artifact_attribute_visitor(t_combat_creature& creature)
	: m_creature(creature)
{
}

VA(0x005d0720, 0x6b)
bool t_artifact_attribute_visitor::visit(t_artifact_effect& effect)
{
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;

	switch (effect.get_effect())
	{
	case k_artifact_effect_block_chance:
		m_creature.set_block_chance(effect.get_amount());
		break;
	case k_artifact_effect_combat_movement:
		m_creature.add_movement(effect.get_amount());
		break;
	case k_artifact_effect_guardian_robe:
		m_creature.set_guardian_robe(effect.get_amount());
		break;
	}
	return false;
}

VA(0x005d0790, 0x2b)
bool t_artifact_attribute_visitor::visit_ability(t_artifact_prop::t_give_ability& effect)
{
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;
	m_creature.set_ability(effect.get_ability(), true);
	return false;
}

VA(0x005d07c0, 0xd3)
bool t_artifact_attribute_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
{
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;
	if (effect.get_effect() != k_artifact_effect_spell)
		return false;
	m_creature.set_spell(effect.get_spell(), t_combat_action_message(), 0, k_spell_source_artifact);
	return false;
}

VA(0x005d08a0, 0x127)
bool t_artifact_attribute_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect& effect)
{
	if (effect.get_effect() != k_artifact_effect_immunity)
		return false;
	if (effect.get_target() != k_artifact_target_owner && effect.get_target() != k_artifact_target_all)
		return false;

	t_spell_set const&          spells = effect.get_spells();
	t_spell_set::const_iterator it;
	t_artifact_spell_immunity   immunity;

	immunity.artifact_name = m_artifact->get_name(true);
	for (it = spells.begin(); it != spells.end(); ++it)
	{
		immunity.spell = *it;
		m_creature.add_immunity(immunity);
	}
	return false;
}

VA(0x005d09d0, 0x73)
void check_artifacts(t_combat_creature& creature)
{
	t_hero const* hero = creature.get_hero();

	if (hero == NULL)
		return;

	t_artifact_attribute_visitor visitor(creature);

	hero->accept(visitor);
}

t_spell_attack_visitor::t_spell_attack_visitor(t_combat_creature& attacker, t_combat_creature& target, bool ranged)
	: m_attacker(attacker), m_target(target)
{
	m_ranged = ranged;
}

VA(0x005d0a50, 0x1df)
bool t_spell_attack_visitor::visit_spell_attack(t_artifact_prop::t_spell_with_attack_base& effect)
{
	if (!effect.affects(m_ranged))
		return false;

	t_battlefield& battlefield = m_attacker.get_battlefield(); // Dead in retail (never used)
	std::string    text;

	text = replace_keywords(k_combat_action_cause_effect, "%spell", get_short_spell_name(effect.get_spell()));
	cast_and_mirror(&m_attacker, &m_target, effect.get_spell(), text);
	return false;
}

VA(0x005d0c40, 0x83)
void check_artifact_spell_attack(t_combat_creature& attacker, t_combat_creature& target, bool ranged)
{
	t_hero const* hero = attacker.get_hero();

	if (hero == NULL)
		return;

	t_spell_attack_visitor visitor(attacker, target, ranged);

	hero->accept(visitor);
}
