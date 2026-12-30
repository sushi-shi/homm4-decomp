#ifndef EDITOR_SELECT_SKILL_H
#define EDITOR_SELECT_SKILL_H

#include <bitset>

#include "skill.h"

namespace editor
{
	// Lets the player choose one of the allowed skills and its mastery. False if the dialog was cancelled.
	bool select_skill(t_skill& skill, std::bitset<k_skill_type_count> const& allowed_skills);
}

#endif
