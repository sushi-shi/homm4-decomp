// How much the computer players want something, as the author of a map chose it.
#ifndef AI_IMPORTANCE_H
#define AI_IMPORTANCE_H

// Only is_fixed_army() asks for it, and only whether that of an army is k_ai_importance_normal. The
// importance of towns, heroes, players, artifacts and spells is read and saved, and nobody asks.
//
// The names are those of the texts in the campaign editor (ai_importance_normal, _high, _vital).
//
// Evidence: the editor fills its list of the three with the numbers 0, 1, 2 in this order
// (campaign_editor.exe, 0x0044e620); the readers of the two maps of importances in the game allow
// three values and never store 0.
enum t_ai_importance
{
	k_ai_importance_normal,
	k_ai_importance_high,
	k_ai_importance_vital,
	k_ai_importance_count
};

#endif
