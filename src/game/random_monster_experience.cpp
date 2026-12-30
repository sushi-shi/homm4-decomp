#include "precompiled.h"

#include "random_monster_experience.h"

#include "random.h"

#include <assert.h>

int const k_monster_level_count = 4;

DATA_AT(0x00990028)
static double const k_monster_difficulty[k_difficulty_count] = { 0.6667, 1.0, 1.5, 2.0, 3.0 };

// What the monsters of a level are worth together: the two tables multiplied, and a fifth of that
// more or less.
//
//     level                  1           2           3            4
//     experience * count     310         775         1860         4960
//     from .. to          248 .. 372  620 .. 930  1488 .. 2232  3968 .. 5952
DATA_AT(0x00990050)
static int const k_experience[k_monster_level_count] = { 155, 310, 620, 1240 };

DATA_AT(0x00990060)
static double const k_monster_count[k_monster_level_count] = { 2.0, 2.5, 3.0, 4.0 };

VA(0x007f4520, 0xc)
double get_monster_difficulty(t_difficulty difficulty)
{
	return k_monster_difficulty[difficulty];
}

VA(0x007f4530, 0x37)
void get_random_monster_experience_range(int level, int& minimum, int& maximum)
{
	assert(level >= 1 && level <= k_monster_level_count);

	double experience = k_experience[level - 1] * k_monster_count[level - 1];

	minimum = experience * 0.8;
	maximum = experience * 1.2;
}

VA(0x007f4570, 0x6d)
int get_random_monster_experience(int level)
{
	int minimum;
	int maximum;

	get_random_monster_experience_range(level, minimum, maximum);
	return random(minimum, maximum);
}
