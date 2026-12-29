// The major subtypes of a school on the adventure map.
//
// Evidence: the eight keywords in get_school_properties at 0x45b7d0 are in this order.
// The editor and the game register the corresponding types separately.
#ifndef SCHOOL_SUBTYPE_H
#define SCHOOL_SUBTYPE_H

enum t_school_subtype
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
