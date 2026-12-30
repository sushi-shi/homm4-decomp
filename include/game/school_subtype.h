// The major subtypes of a school on the adventure map.
#ifndef SCHOOL_SUBTYPE_H
#define SCHOOL_SUBTYPE_H

#include "fixed_ints.h"

enum t_school_subtype : i32
{
	k_magic_university_subtype,
	k_war_college_subtype,
	k_school_of_magic_subtype,
	k_school_of_war_subtype,
	k_library_subtype,
	k_war_institute_subtype,
	k_witch_hut_subtype,
	k_beastmaster_hut_subtype
};

#endif
