// The numbers of a creature or a hero that a bonus can change.
//
// Evidence: a stack keeps one bonus for each of 16 types (the constructor at 0x00650f40 clears them). The types with
// a name are those that the scripts' actions and icons use; the names of the constants are ours.
#ifndef STAT_TYPE_H
#define STAT_TYPE_H

enum t_stat_type
{
	k_stat_luck,
	k_stat_morale,
	k_stat_attack,
	k_stat_unknown_3,
	k_stat_defense,
	k_stat_unknown_5,
	k_stat_speed,
	k_stat_maximum_spell_points,
	k_stat_count = 16
};

#endif
