// What things are worth to the computer player.
#ifndef AI_VALUE_H
#define AI_VALUE_H

#include <vector>

#include "fixed_ints.h"
#include "artifact.h"
#include "skill.h"
#include "spell.h"
#include "town_type.h"

class t_creature_array;
class t_creature_stack;
class t_hero;
class t_single_use_object;
class t_qualified_adv_object_type;

// What an artifact is worth to a hero of an army, and what the hero has to take off for it.
struct t_artifact_value_query
{
	t_artifact_value_query();
	t_artifact_value_query(t_creature_array const* army, t_creature_stack const* stack, t_artifact_type type);

	float get_value() const
	{
		return value - replaced_value;
	}

	t_creature_array const*      army;
	t_artifact                   artifact;
	t_creature_stack const*      stack;
	float                        replaced_value; // of the artifacts that the hero wears in these places
	std::vector<t_artifact_slot> slots;
	bool                         is_rejected; // what the hero wears is worth more
	float                        value; // of the artifact alone
};

extern float const k_ai_creature_value_modifier;
extern i32 const   k_ai_mine_value_multiplier; // the days of production that count for the computer player

i32  get_player_number(t_creature_array const& army);
bool player_can_afford(t_creature_array const* army, i32 gold);

// How much more a hero's spells do by skills and artifacts, 0 for as much as without them.
float ai_get_spell_power_bonus(t_spell spell, t_hero const* hero);
float ai_get_spell_damage(t_spell spell, t_hero const* hero);

float ai_bonus_for_luck(i32 luck);
float ai_bonus_for_morale(i32 morale);

// How much more the creatures of an army are worth with its heroes, 0 for as much as without them.
float ai_bonus_for_generalship_skills(t_creature_array const* army, bool including_dead);

// A bonus from a place that the army may visit; the stacks that still have one
// from there get nothing.
float ai_value_of_luck_change(t_creature_array const& army, t_qualified_adv_object_type const& source, i32 change);
float ai_value_of_morale_change(t_creature_array const& army, t_qualified_adv_object_type const& source, i32 change);

float ai_value_of_xp(t_creature_array const* army, i32 experience);
float ai_value_of_xp_for_army(t_creature_array const* army, i32 experience);

float ai_value_of_additional_damage(t_creature_stack const* stack, bool ranged, i32 low, i32 high);
float ai_value_of_additional_damage(t_creature_stack const* stack, bool ranged, i32 damage);
float ai_value_of_additional_damage(t_creature_stack const* stack, i32 damage);
float ai_value_of_additional_damage(t_creature_stack const* stack, i32 low, i32 high);
float ai_value_of_additional_hit_points(float additional_defense, float defense, float value);
float ai_value_of_additional_hit_points(t_creature_stack const* stack, i32 hit_points);
float ai_value_of_additional_move_speed(t_creature_stack const* stack, i32 speed);
float ai_value_of_additional_speed(t_creature_stack const* stack, i32 speed);
float ai_value_of_additional_speed(t_creature_array const* army, i32 speed);
float ai_value_of_additional_move_speed(t_creature_array const* army, i32 speed);
float ai_value_of_additional_spell_points(t_hero const* hero, i32 spell_points);

bool  ai_wants_primary_skill(t_hero const* hero, t_skill_type skill, t_creature_array const* army);
float ai_value_of_skill_increase(t_hero const* hero, t_skill skill, t_creature_array const* army, bool including_related);
float ai_value_of_skill_increase_minus_cost(t_hero const* hero, t_skill skill, i32 cost, t_creature_array const* army,
                                            bool including_related);

// The skills from the first to the last that a place could teach the heroes of an army. The place
// is not 0 if a hero can visit it only once.
float ai_average_of_upgradable_skill_value(float cost, t_skill_type first, t_skill_type last, t_creature_array const* army,
                                           t_single_use_object const* object);
float ai_average_of_upgradable_skill_value(t_hero const* hero, float cost, t_skill_type first, t_skill_type last,
                                           t_creature_array const* army, t_single_use_object const* object);
float ai_summed_primary_skill_value(float cost, bool might, t_creature_array const* army, t_single_use_object const* object);
float ai_summed_skill_value(float cost, t_skill_type first, t_skill_type last, t_creature_array const* army);

float ai_value_of_generic_damage_spell_amount(t_hero const* hero, i32 amount);
float ai_value_of_generic_spell(t_hero const* hero, t_creature_array const* army, t_town_type alignment, i32 level);
float ai_value_of_spell(t_hero const* hero, t_spell spell, t_creature_array const* army, bool ignore_requirements);
// Which spell of the hero does the most damage; the damage goes into value.
t_spell ai_get_best_spell(t_hero const* hero, t_creature_array const* army, i32& value);

// The value for the hero, less than 0 if the hero should keep what is worn: only for both hands,
// the rings and the miscellaneous places.
float ai_value_of_artifact(t_artifact_value_query& query);
float ai_value_of_artifact_simple(t_creature_array const& army, t_artifact_type type);

// Gives the artifact to the hero who gains the most by it, and what that hero
// takes off to the others.
float ai_give_artifact_to_army(t_creature_array& army, t_artifact const& artifact);

#endif
