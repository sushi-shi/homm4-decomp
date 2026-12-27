// The numbers of a creature or a hero that a bonus can change.
#ifndef STAT_TYPE_H
#define STAT_TYPE_H

#include "fixed_ints.h"

enum t_stat_type : i32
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

i32 const k_max_luck = 10; // the least is -10, for the morale too
i32 const k_max_morale = 10;

#endif
