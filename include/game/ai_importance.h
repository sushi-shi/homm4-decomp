// How much the computer players want something, as the author of a map chose it.
#ifndef AI_IMPORTANCE_H
#define AI_IMPORTANCE_H

// Evidence: the readers of the two maps of importances allow three values and never store 0. The names are ours.
enum t_ai_importance
{
	k_ai_importance_normal,
	k_ai_importance_1,
	k_ai_importance_2,
	k_ai_importance_count
};

#endif
