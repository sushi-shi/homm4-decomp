#include "precompiled.h"

#include "select_skill_from_set.h"

#include "enum_operators.h"
#include "random.h"
#include "va.h"

#include <assert.h>

VA(0x0083ce40, 0xe8)
t_skill_type select_skill_from_set(t_skill_set const& skills, t_skill_set const& preferred_skills)
{
	t_skill_set const* set;

	if (preferred_skills.any())
		set = &preferred_skills;
	else
	{
		assert(skills.any());
		set = &skills;
	}

	unsigned int choice = random(0, set->count() - 1);
	t_skill_type skill = k_skill_tactics;

	while (skill < k_skill_type_count && !set->at(skill))
		enum_incr(skill);
	while (choice != 0)
	{
		enum_incr(skill);
		while (skill < k_skill_type_count && !set->at(skill))
			enum_incr(skill);
		choice--;
	}
	assert(skill < k_skill_type_count);
	return skill;
}
