// What a hero has learned at a university: the skill for each of the four places, no mastery
// where it has learned nothing.
#ifndef UNIVERSITY_DIPLOMA_H
#define UNIVERSITY_DIPLOMA_H

#include <map>

#include "fixed_ints.h"
#include "skill.h"

struct t_university_diploma
{
	t_skill skills[4];
};

// By the number of the university.
class t_university_diploma_array : public std::map<i32, t_university_diploma>
{
};

#endif
