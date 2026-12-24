// What a hero may still learn at a university that it has visited.
//
// Evidence: the size and the four skills come from t_hero::read(); the debug map has the names.
#ifndef UNIVERSITY_DIPLOMA_H
#define UNIVERSITY_DIPLOMA_H

#include <map>

#include "skill.h"

struct t_university_diploma
{
	t_skill skills[4];
};

// By the number of the university.
class t_university_diploma_array : public std::map<int, t_university_diploma>
{
};

#endif
