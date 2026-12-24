// What the game knows about each skill. This header has only the functions that the scripts use.
#ifndef SKILL_PROPERTIES_H
#define SKILL_PROPERTIES_H

#include <vector>

#include "skill.h"

t_skill_type                get_primary_skill(t_skill_type type);
std::vector<t_skill> const& get_requirements(t_skill const& skill); // what a hero must have before this skill

#endif
