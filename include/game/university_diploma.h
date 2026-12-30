// What a hero has learned at a university: the skill for each of the four places, no mastery
// where it has learned nothing.
//
// Evidence: the size and the four skills come from t_hero::read(); the debug map has the names.
#ifndef UNIVERSITY_DIPLOMA_H
#define UNIVERSITY_DIPLOMA_H

#include <map>

#include "skill.h"

int const k_school_skill_count = 4; // that the seminary or the university of a town teaches

struct t_university_diploma
{
	t_skill skills[k_school_skill_count];
};

// By the number of the university.
class t_university_diploma_array : public std::map<int, t_university_diploma>
{
}; // SIZE(t_university_diploma_array, 0x10)

#endif
