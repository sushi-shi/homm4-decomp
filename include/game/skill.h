// A skill at the level to which a hero masters it.
#ifndef SKILL_H
#define SKILL_H

#include "fixed_ints.h"
#include "skill_type.h"

#include <streambuf>

i32 const k_primary_skill_limit = 5; // that one hero can have

struct t_skill
{
	t_skill()
		: type(k_skill_none), mastery(k_mastery_none)
	{
	}
	t_skill(t_skill_type new_type, t_skill_mastery new_mastery)
		: type(new_type), mastery(new_mastery)
	{
	}

	bool operator==(t_skill const& other) const
	{
		return type == other.type && mastery == other.mastery;
	}
	bool operator!=(t_skill const& other) const
	{
		return type != other.type || mastery != other.mastery;
	}

	t_skill_type    type;
	t_skill_mastery mastery;
};

bool read(std::streambuf& stream, t_skill& skill);
bool write(std::streambuf& stream, t_skill const& skill);

#endif
