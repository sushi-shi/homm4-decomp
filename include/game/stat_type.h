// The numbers of a creature or a hero that a bonus can change.
//
// Evidence: a stack keeps one bonus for each of 16 types (the constructor at 0x00650f40 clears
// them). The types with a name are those that the scripts' actions and icons use; the names of the
// constants are ours. Nothing gives a bonus of type 3 or 15 and nothing asks for one. The pictures
// of icons.stats (shots, melee and ranged attack and defense and others) and the attributes of the
// campaign editor have no numbers, so that they do not tell which it was.
#ifndef STAT_TYPE_H
#define STAT_TYPE_H

enum t_stat_type
{
	k_stat_luck,
	k_stat_morale,
	k_stat_attack,
	k_stat_unknown_3,
	k_stat_defense,
	k_stat_adventure_movement,
	k_stat_speed,
	k_stat_maximum_spell_points,
	k_stat_grass_mastery,
	k_stat_rough_mastery,
	k_stat_swamp_mastery,
	k_stat_volcanic_mastery,
	k_stat_snow_mastery,
	k_stat_sand_mastery,
	k_stat_dirt_mastery,
	k_stat_unknown_15,
	k_stat_type_count
};

int const k_max_luck = 10; // the least is -10, for the morale too
int const k_max_morale = 10;

#endif
