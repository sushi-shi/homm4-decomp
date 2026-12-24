#include "precompiled.h"

#include "artifact_effect_visitor.h"

#include "va.h"

VA(0x0054e5a0, 0x7)
t_artifact_effect_visitor::~t_artifact_effect_visitor()
{
}

bool t_artifact_effect_visitor::visit(t_artifact_effect&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_ability(t_artifact_prop::t_give_ability&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_aligned_bonus(t_artifact_prop::t_aligned_bonus_base&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_combat(t_artifact_prop::t_combat&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_damage(t_artifact_prop::t_damage_bonus_base&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_growth(t_artifact_prop::t_creature_growth&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_income(t_artifact_prop::t_income&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_movement(t_artifact_prop::t_movement&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_skill(t_artifact_prop::t_skill_effect&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_spell(t_artifact_prop::t_single_spell&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_spell_attack(t_artifact_prop::t_spell_with_attack_base&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_spell_charges(t_artifact_prop::t_spell_charges_base&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_spell_cost(t_artifact_prop::t_spell_cost_base&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect&)
{
	return false;
}

bool t_artifact_effect_visitor::visit_cast_once(t_artifact_prop::t_cast_once_in_combat_base&)
{
	return false;
}
