// How hard a game or a map is.
#ifndef DIFFICULTY_H
#define DIFFICULTY_H

#include "fixed_ints.h"

enum t_difficulty : i32
{
	k_difficulty_novice,
	k_difficulty_intermediate,
	k_difficulty_advanced,
	k_difficulty_expert,
	k_difficulty_champion,
	k_difficulty_count
};

// The words for a picture and for the help of the interface.
extern char const* const k_difficulty_icon_names[k_difficulty_count];
extern char const* const k_difficulty_help_names[k_difficulty_count];

#endif
