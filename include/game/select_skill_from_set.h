#ifndef SELECT_SKILL_FROM_SET_H
#define SELECT_SKILL_FROM_SET_H

#include "skill_set.h"

// A random one of the preferred skills, whether it is among `skills` or not. Without any, a random
// one of `skills`.
t_skill_type select_skill_from_set(t_skill_set const& skills, t_skill_set const& preferred_skills);

#endif
