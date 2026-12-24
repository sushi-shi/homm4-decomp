// What things are worth to the computer player. This header has only what the units matched so far use.
#ifndef AI_VALUE_H
#define AI_VALUE_H

#include <vector>

#include "artifact.h"
#include "skill.h"

class t_creature_array;
class t_creature_stack;
class t_hero;

// What an artifact is worth to a hero of an army, and what the hero has to take off for it.
struct t_artifact_value_query
{
	t_artifact_value_query(t_creature_array const* army, t_creature_stack const* stack, t_artifact_type type);

	t_creature_array const*      army;
	t_artifact                   artifact;
	t_creature_stack const*      stack;
	float                        replaced_value; // of the artifacts that the hero wears in these places
	std::vector<t_artifact_slot> slots;
	bool                         is_rejected; // what the hero wears is worth more
	float                        value; // of the artifact alone
};

extern float const k_ai_value_of_experience; // of one point

float ai_value_of_artifact(t_artifact_value_query& query);

float ai_value_of_skill_increase(t_hero const* hero, t_skill skill, t_creature_array const* army, bool unknown);
bool  ai_wants_primary_skill(t_hero const* hero, t_skill_type skill, t_creature_array const* army);

float ai_value_of_additional_damage(t_creature_stack const* stack, bool ranged, int low, int high);
float ai_value_of_additional_damage(t_creature_stack const* stack, int low, int high);
float ai_value_of_additional_hit_points(t_creature_stack const* stack, int amount);
float ai_value_of_additional_speed(t_creature_stack const* stack, int amount);
float ai_value_of_additional_spell_points(t_hero const* hero, int amount);
float ai_give_artifact_to_army(t_creature_array& army, t_artifact const& artifact);
float ai_value_of_xp(t_creature_array const* army, int experience);

float ai_bonus_for_luck(int luck);
float ai_bonus_for_morale(int morale);

// How much more the creatures of an army are worth with its heroes, 0 for as much as without them.
float ai_bonus_for_generalship_skills(t_creature_array const* army, bool including_dead);

#endif
