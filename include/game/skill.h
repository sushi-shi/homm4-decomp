// A skill at the level to which a hero masters it.
#ifndef SKILL_H
#define SKILL_H

#include "skill_type.h"

struct t_skill
{
	t_skill_type    type;
	t_skill_mastery mastery;
};

#endif
