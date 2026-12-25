// How much the computer players want something, as the author of a map chose it.
#ifndef AI_IMPORTANCE_H
#define AI_IMPORTANCE_H

// The names are those of the texts in the campaign editor (ai_importance_normal, _high, _vital).
enum t_ai_importance
{
	k_ai_importance_normal,
	k_ai_importance_high,
	k_ai_importance_vital,
	k_ai_importance_count
};

#endif
