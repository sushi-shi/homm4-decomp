// How strong the wandering monsters of each level are.
#ifndef RANDOM_MONSTER_EXPERIENCE_H
#define RANDOM_MONSTER_EXPERIENCE_H

#include "fixed_ints.h"
#include "difficulty.h"

// The factor for the number of monsters.
double get_monster_difficulty(t_difficulty difficulty);

// Monsters of a random level are as strong as those of this one.
i32 const k_random_monster_level = 3;

// How much experience the monsters of a level, 1 to 4, are worth together.
i32  get_random_monster_experience(i32 level);
void get_random_monster_experience_range(i32 level, i32& minimum, i32& maximum);

#endif
