#ifndef SCORE_COMPUTER_H
#define SCORE_COMPUTER_H

#include "creature_type.h"

// The creature that stands for this score, by its value among all creatures. max_score gives the best one.
t_creature_type get_rank_creature(int score, int max_score);

#endif
