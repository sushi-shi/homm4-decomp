// What kinds of objects stand on a battlefield, as saved games number them.
#ifndef COMBAT_OBJECT_TYPE_H
#define COMBAT_OBJECT_TYPE_H

#include "fixed_ints.h"

enum t_combat_object_type : i32
{
	k_combat_object_none,
	k_combat_object_compound,
	k_combat_object_creature,
	k_combat_object_label,
	k_combat_object_castle_gate,
	k_combat_object_quicksand,
	k_combat_object_stationary,
	k_combat_object_unsaved,
	k_combat_object_type_count
};

#endif
