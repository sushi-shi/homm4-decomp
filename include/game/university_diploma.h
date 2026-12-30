// What a hero has learned at a university: the skill for each of the four places, no mastery
// where it has learned nothing.
#ifndef UNIVERSITY_DIPLOMA_H
#define UNIVERSITY_DIPLOMA_H

#include <map>

#include "fixed_ints.h"
#include "skill.h"

i32 const k_school_skill_count = 4; // that the seminary or the university of a town teaches

struct t_university_diploma
{
	t_skill skills[k_school_skill_count];
};

// By the number of the university.
class t_university_diploma_array : public std::map<i32, t_university_diploma>
{
};

#endif
