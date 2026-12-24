#include "precompiled.h"

#include "select_skill_from_set.h"

#include "enum_operators.h"
#include "random.h"
#include "va.h"

VA(0x0083ce40, 0xe8)
t_skill_type select_skill_from_set(t_skill_set const& skills, t_skill_set const& preferred_skills)
{
	t_skill_set const& set = preferred_skills.none() ? skills : preferred_skills;
	unsigned int       choice = random(set.count());
	t_skill_type       skill;

	for (skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
	{
		if (set.at(skill))
			break;
	}
	while (choice != 0)
	{
		for (enum_incr(skill); skill < k_skill_type_count; enum_incr(skill))
		{
			if (set.at(skill))
				break;
		}
		choice--;
	}
	return skill;
}
