#include "precompiled.h"

#include "town_school_skills.h"

#include "enum_operators.h"
#include "skill_properties.h"
#include "va.h"

VA(0x008a99d0, 0x1bc)
t_skill_set const& get_possible_town_school_skills(t_town_type town_type)
{
	DATA(0x00ad03b0)
	static t_skill_set s_no_skills;
	DATA(0x00ad03a8)
	static t_skill_set s_order_skills;
	DATA(0x00ad03a0)
	static t_skill_set s_life_skills;
	DATA(0x00ad03b9)
	static bool s_initialized = false;

	if (!s_initialized)
	{
		t_skill_type skill;

		s_initialized = true;
		for (skill = k_skill_tactics; skill < k_skill_type_count; enum_incr(skill))
		{
			if (is_primary_skill(skill))
				continue;
			switch (get_primary_skill(skill))
			{
			case k_skill_life:
			case k_skill_order:
				s_order_skills[skill] = true;
				s_life_skills[skill] = true;
				break;
			case k_skill_tactics:
			case k_skill_toughness:
			case k_skill_nature:
				s_life_skills[skill] = true;
				break;
			case k_skill_scouting:
			case k_skill_nobility:
			case k_skill_death:
				s_order_skills[skill] = true;
				break;
			}
		}
	}
	switch (town_type)
	{
	case k_town_life:
		return s_life_skills;
	case k_town_order:
		return s_order_skills;
	}
	return s_no_skills;
}
