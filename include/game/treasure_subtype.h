// The subtypes of a treasure on the adventure map.
#ifndef TREASURE_SUBTYPE_H
#define TREASURE_SUBTYPE_H

#include "fixed_ints.h"

enum t_treasure_subtype : i32
{
	k_travelers_backpack_subtype,
	k_mages_chest_subtype,
	k_treasure_chest_subtype,
	k_sea_chest_subtype
};

#endif
