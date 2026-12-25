#ifndef TOWN_SCHOOL_SKILLS_H
#define TOWN_SCHOOL_SKILLS_H

#include "skill_set.h"
#include "town_type.h"

// The secondary skills that the school of such a town can teach. Only towns of
// life and of order have one.
t_skill_set const& get_possible_town_school_skills(t_town_type town_type);

#endif
