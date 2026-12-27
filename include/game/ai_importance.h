// How much the computer players want something, as the author of a map chose it.
#ifndef AI_IMPORTANCE_H
#define AI_IMPORTANCE_H

#include "fixed_ints.h"

// Only is_fixed_army() asks for it, and only whether that of an army is k_ai_importance_normal. The
// importance of towns, heroes, players, artifacts and spells is read and saved, and nobody asks.
//
// The names are those of the texts in the campaign editor (ai_importance_normal, _high, _vital).
enum t_ai_importance : i32
{
	k_ai_importance_normal,
	k_ai_importance_high,
	k_ai_importance_vital,
	k_ai_importance_count
};

#endif
