// What the game knows about each class of heroes: its name, its alignment and
// the skills that lead to it.
#ifndef HERO_CLASS_PROPERTIES_H
#define HERO_CLASS_PROPERTIES_H

#include <string>
#include <vector>

#include "fixed_ints.h"
#include "hero_class.h"
#include "skill.h"
#include "town_type.h"

// The model of a hero in combat, by its keywords "fighter", "archer" and "mage".
enum t_hero_combat_model_type : i32
{
	k_hero_model_fighter,
	k_hero_model_archer,
	k_hero_model_mage,
	k_hero_model_count
};

// In a map, for the level of a hero whose author has set none:
// compute_default_experience_level() gives it.
i32 const k_hero_level_from_skills = 0;

// The level of a hero of that class who has these skills, at most 40.
i32                         compute_default_experience_level(t_hero_class hero_class, std::vector<t_skill> const& skills);
t_town_type                 get_alignment(t_hero_class hero_class);
t_hero_class                get_best_class(std::vector<t_skill> const& skills);
std::string                 get_class_description(t_hero_class hero_class);
std::string                 get_class_name(t_hero_class hero_class);
// How well the skills fit the class.
i32                         get_class_weight(t_hero_class hero_class, std::vector<t_skill> const& skills);
// For example "hero.life_archer_female".
std::string                 get_combat_type_keyword(t_town_type alignment, t_hero_combat_model_type type, bool is_male);
t_hero_class                get_hero_class(std::string const& keyword);
// What a town of that alignment asks for each of the first classes; 0 if it does not have them.
void                        get_hero_hiring_cost(t_town_type alignment, i32* const costs);
std::string                 get_keyword(t_hero_class hero_class);
// How likely the class is to be offered the skill.
i32                         get_skill_weight(t_hero_class hero_class, t_skill_type skill);
std::vector<t_skill> const& get_starting_skills(t_hero_class hero_class);
// For example "life_might_female".
std::string                 get_type_keyword(t_town_type alignment, bool is_male, bool is_magic);
bool                        is_spellcaster(t_hero_class hero_class);

#endif
