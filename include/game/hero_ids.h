// The numbers of portraits and biographies that stand for none of those that the game has.
#ifndef HERO_IDS_H
#define HERO_IDS_H

#include "fixed_ints.h"

// The author of a map leaves the portrait of a hero open: t_hero::derandomize() takes that of a
// hero of the class and the sex.
i32 const k_random_portrait = -1;

// Of a portrait that belongs to no hero of the game, and of a hero without a story of the game.
enum
{
	k_no_biography = -1
};

#endif
