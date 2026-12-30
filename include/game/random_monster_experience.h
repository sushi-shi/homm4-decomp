// How strong the wandering monsters of each level are.
#ifndef RANDOM_MONSTER_EXPERIENCE_H
#define RANDOM_MONSTER_EXPERIENCE_H

#include "difficulty.h"

// The factor for the number of monsters.
double get_monster_difficulty(t_difficulty difficulty);

// Monsters of a random level are as strong as those of this one. The name is ours.
int const k_random_monster_level = 3;

// How much experience the monsters of a level, 1 to 4, are worth together.
int  get_random_monster_experience(int level);
void get_random_monster_experience_range(int level, int& minimum, int& maximum);

#endif
