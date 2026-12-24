// How hard a game or a map is.
//
// Evidence: five numbers; get_monster_difficulty has a factor for each. The names of the constants are ours, after the
// words of the manual.
#ifndef DIFFICULTY_H
#define DIFFICULTY_H

enum t_difficulty
{
	k_difficulty_novice,
	k_difficulty_intermediate,
	k_difficulty_advanced,
	k_difficulty_champion,
	k_difficulty_heroic,
	k_difficulty_count
};

#endif
