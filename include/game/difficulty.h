// How hard a game or a map is.
//
// Evidence: five numbers; get_monster_difficulty has a factor for each. The names of the constants
// are ours, after the words that the game shows: Novice, Intermediate, Advanced, Expert, Champion.
#ifndef DIFFICULTY_H
#define DIFFICULTY_H

enum t_difficulty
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
