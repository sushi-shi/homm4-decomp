// What the game expects of a combat, in words.
#ifndef ESTIMATE_OUTCOME_H
#define ESTIMATE_OUTCOME_H

#include <string>

class t_creature_array;

std::string get_outcome_text(t_creature_array& defender); // for the army that the player has selected

#endif
