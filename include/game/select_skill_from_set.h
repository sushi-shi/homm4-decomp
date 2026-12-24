#ifndef SELECT_SKILL_FROM_SET_H
#define SELECT_SKILL_FROM_SET_H

#include "skill_set.h"

// A random skill of the preferred ones, or of the others if none is preferred.
t_skill_type select_skill_from_set(t_skill_set const& skills, t_skill_set const& preferred_skills);

#endif
